// input.h - menus and input: keys, touch, the --sim JSON report and dump, scripted test input, boot colours, branch scans.
// Part of game.cpp, which includes it at this point: one translation unit, so this uses whatever is declared
// above its #include there, and what follows the #include can use what is declared here.
#pragma once
// ------------------------------------------------------------------ menus / input events
// 2.9.3 roam after the race: from the results (ENTER / A / OK) the race's own world carries on as free roam, from where your
// car stopped: the racers go home, the mini Wardens and the town's pick-ups come out, keys are there to find. The pause
// menu's quit goes back to the menus as ever. Not after an online race, a championship round, the editors' test drives
static int roamAfters = 0;   // (tests) how many times a race went on into roam
static bool roamAfterOk() {
#ifdef FCF_EDITOR
    if (ed::testing || evx::testing) return false;
#endif
    return !netRace && !nc.on && !champOn && !secret::on;
}
static void detailChanged();   // (foot.h: the guns' meshes built again for the new detail)
static void roamAfter() {
    V3 at = player.pos; float yaw = player.yaw;
    W.clearBarriers();   // (5.0.2 roaming on after the race: its fences down)
    footReset(); exploreMode = true; rampage = false; trialMode = false; raceLaps = 99; countdown = 0; introT = 0; timeUp = false; place = 1; wrongT = 0;
    if (player.dead) respawn(player); else { player.pos = at; player.yaw = yaw; } player.vel = V3(); player.vf = 0; player.hp = 100; player.shield = 0;
    rockets.clear(); miniReset(); sayClear(); state = RACE; roamAfters++;
    char b[64]; snprintf(b, sizeof b, "ROAM  -  %s", W.def->name); say(b, SAY_INFO, 3.5f); say("FIND THE KEYS  -  WATCH THE ROOFS", SAY_INFO, 3.0f);
}
static void onKey(SDL_Keycode k, int sc = 0) {
    auto blip = [] { tone(700, 0.08f, 0.3f, 2); }; auto ok = [] { tone(520, 0.12f, 0.4f, 2); tone(1040, 0.2f, 0.4f, 2, 0, 0.08f); };
    int np = chromeUnlocked ? NPAINT : NPAINT - 1;
#ifdef FCF_EDITOR
    if (evx::testing && !netRace && evx::tape::key(k)) return;   // the preview's tape: pause, back, on, speed
    if (evx::testing && !netRace) { if (k == SDLK_F4 && (state == RACE || state == PAUSED || state == RESULTS)) { evx::resume(); return; } if (state != RACE && state != PAUSED && state != RESULTS) evx::testing = false; }
    if (state == EVEDIT) { evx::key(k); return; }
    if (ed::testing && !netRace) { if (k == SDLK_F4 && (state == RACE || state == PAUSED || state == RESULTS)) { ed::resume(); return; } if (state != RACE && state != PAUSED && state != RESULTS) ed::testing = false; }
#endif
    if (k == SDLK_m && state != NETJOIN && state != EDIT && !(state == RACE && (bindHit(B_CAM, sc) || bindHit(B_RESET, sc) || bindHit(B_FIRE, sc)))) {
        if (radio::url.empty()) { snd.musicOn = !snd.musicOn; return; }
        // 2.9.9.6 with a station: RADIO -> OWN -> OFF -> RADIO (the radio plays in the races; the menus keep their own)
        if (!snd.musicOn) { snd.musicOn = true; optRadio = 1; say("MUSIC: RADIO IN THE RACES", SAY_INFO, 2); }
        else if (optRadio) { optRadio = 0; say("MUSIC: YOUR OWN", SAY_INFO, 2); } else { snd.musicOn = false; say("MUSIC: OFF", SAY_INFO, 2); }
        saveCfg(); return; }
    switch (state) {
    case OPTS: {
        int rows = optPage == 0 ? NBIND : optPage == 1 ? NVIDROWS : optPage == 2 ? NSTICKROWS : NAUDROWS;
        if (k == SDLK_ESCAPE) { saveCfg(); state = optReturn; ok(); break; }
        if (k == SDLK_TAB || k == SDLK_F1) { optPage = (optPage + 1) % 4; optRow = 0; if (optPage == 3) findSongs(); blip(); break; }   // (2.9.5 pages: keys, video, sticks; 2.9.9.9 audio)
        if (k == SDLK_PAGEUP) { optPage = (optPage + 3) % 4; optRow = 0; if (optPage == 3) findSongs(); blip(); break; }
        if (k == SDLK_UP) { optRow = (optRow + rows - 1) % rows; blip(); } if (k == SDLK_DOWN) { optRow = (optRow + 1) % rows; blip(); }
        if (optPage == 0) {
            if (k == SDLK_LEFT || k == SDLK_RIGHT) { optCol ^= 1; blip(); } if (k == SDLK_RETURN) { optCapture = true; blip(); }
            if (k == SDLK_DELETE) { binds[optRow][optCol] = 0; saveCfg(); } if (k == SDLK_F5) { bindDefaults(); saveCfg(); ok(); }
        } else if (optPage == 2 && (k == SDLK_LEFT || k == SDLK_RIGHT)) {   // 2.9.5 the sticks
            int d = k == SDLK_RIGHT ? 1 : -1; blip();
            if (optRow == 0) optSteerSens = std::max(50, std::min(200, optSteerSens + d * 10)); if (optRow == 1) optAimSens = std::max(25, std::min(300, optAimSens + d * 25));
            if (optRow == 2) { optTouchSteer ^= 1; touchLaid = -1; } if (optRow == 3) optTouchWide = std::max(0, std::min(2, optTouchWide + d));
            if (optRow == 4) optAI = std::max(0, std::min(2, optAI + d));
            if (optRow == 5) optShoulder ^= 1;   // (2.9.9.26)
            saveCfg();
        } else if (optPage == 3 && (k == SDLK_LEFT || k == SDLK_RIGHT)) {   // 2.9.9.9 the sound
            int d = k == SDLK_RIGHT ? 1 : -1; blip();
            if (optRow < 5) optVol[optRow] = std::max(0, std::min(150, optVol[optRow] + d * 10));
            if (optRow == 5) {   // RADIO (if there is a station) -> YOUR OWN -> OFF
                int m = !snd.musicOn ? 2 : (optRadio && !radio::url.empty()) ? 0 : 1; int n = radio::url.empty() ? 2 : 3;
                int i = (radio::url.empty() ? m - 1 : m); i = (i + d + n) % n; m = radio::url.empty() ? i + 1 : i;
                snd.musicOn = m != 2; if (m == 0) optRadio = 1; if (m == 1) optRadio = 0;
            }
            if (optRow == 6) { int n = (int)songList.size() + 1, i = 0; for (int q = 0; q < (int)songList.size(); q++) if (songList[q] == optSong) i = q + 1;
                i = (i + d + n) % n; optSong = i ? songList[i - 1] : ""; }
            applyAudio(); saveCfg();
        } else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
            int d = k == SDLK_RIGHT ? 1 : -1; blip();
            auto cycle = [&](const int* o, int n, int cur, int lim) { int i = 0; for (int q = 0; q < n; q++) if (o[q] == cur) i = q; for (int t = 0; t < n; t++) { i = (i + d + n) % n; if (o[i] <= lim) break; } return o[i]; };
#ifndef __ANDROID__
            if (optRow == 0) vidFull = !vidFull;
#endif
            if (optRow == 1) { int i = 0; for (int q = 0; q < NRES; q++) if (RES[q][0] == vidW && RES[q][1] == vidH) i = q; for (int t = 0; t < NRES; t++) { i = (i + d + NRES) % NRES; if (RES[i][0] <= deskW && RES[i][1] <= deskH) break; } vidW = RES[i][0]; vidH = RES[i][1]; }
            if (optRow == 2) vidAA = cycle(AA_OPT, 4, vidAA, maxAA); if (optRow == 3) vidAF = cycle(AF_OPT, 5, vidAF, maxAF); if (optRow == 4) vidVsync = !vidVsync; if (optRow == 5) vidBright = std::max(50, std::min(150, vidBright + d * 5));
            if (optRow == 6) optRings = std::max(0, std::min(300, optRings + d * 25)); if (optRow == 7) optMist = std::max(0, std::min(200, optMist + d * 25)); if (optRow == 8) optGrass = std::max(0, std::min(150, optGrass + d * 25)); if (optRow == 9 && detailCanHigh) { optDetail ^= 1; detailChanged(); }   // (3.4)
            if (optRow == 10) optMB = (optMB + d + 3) % 3; if (optRow == 11 && depthCopyOK()) optDof ^= 1;   // (3.6.10.56)
            if (optRow == 12 && rt::available()) { rt::setPreset((rt::preset() + d + 4) % 4); rtWant = rt::preset(); }   // (3.6.10.73)
            if (optRow == 13) optLens = (optLens + d + 3) % 3;   // (4.5.3 the camera lens)
            applyVideo(); saveCfg();
        }
        break; }
    case TITLE:
        if (titlePage == 3) { lesson::pageKey(k); break; }   // 6.1 HOW TO PLAY
        if (titlePage == 2) {   // 6.0 every gauntlet map
            const int n = (int)gnt::maps.size() + 1; if (k == SDLK_UP) { gnt::listAt = (gnt::listAt + n - 1) % n; blip(); } if (k == SDLK_DOWN) { gnt::listAt = (gnt::listAt + 1) % n; blip(); }
            if (k == SDLK_RETURN || k == SDLK_SPACE) { gnt::setMapTo(gnt::listAt - 1); saveCfg(); ok(); titlePage = 1; } if (k == SDLK_ESCAPE) { blip(); titlePage = 1; }
            break;
        }
        if (titlePage == 1) {   // 5.0 the battle royale's menu: a match against bots, domination, online, back
            if (k == SDLK_UP) { brRow = (brRow + 5) % 6; blip(); } if (k == SDLK_DOWN) { brRow = (brRow + 1) % 6; blip(); }
            if (brRow == 4 && (k == SDLK_RETURN || k == SDLK_SPACE)) { ok(); gnt::openList(); titlePage = 2; break; }   // (6.0 the whole list)
            if (brRow == 4 && (k == SDLK_LEFT || k == SDLK_RIGHT)) { gnt::chooseMap(k == SDLK_LEFT ? -1 : 1); saveCfg(); blip(); break; }   // (5.8.7 the gauntlet's map)
            if (k == SDLK_ESCAPE || ((k == SDLK_RETURN || k == SDLK_SPACE) && brRow == 5)) { blip(); titlePage = 0; break; }
            if (k == SDLK_RETURN || k == SDLK_SPACE) { ok(); if (brRow == 0) { titlePage = 0; br::start(); } else if (brRow == 1) { titlePage = 0; br::startDuos(); } else if (brRow == 2) { titlePage = 0; br::startDom(); } else { nc.error[0] = 0; brn::error[0] = 0; nc.skipMenus = false; nc.autoReady = false; state = NETJOIN; srvOpen(); } }
            break;
        }
        if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN) { if (!WEBGAME) { static int above = 0; if (k == SDLK_DOWN || k == SDLK_UP) { if (titleSel >= 2) titleSel = above; else { above = titleSel; titleSel = 2 + above; } } else titleSel ^= 1; blip(); } }   // (5.0 RACING or BATTLE ROYALE; 6.1 HOW TO PLAY below them)
        if ((k == SDLK_h || ((k == SDLK_RETURN || k == SDLK_SPACE) && titleSel == 2)) && !WEBGAME) { ok(); lesson::openPage(); break; }
        if ((k == SDLK_l || ((k == SDLK_RETURN || k == SDLK_SPACE) && titleSel == 3)) && !WEBGAME) { ok(); lan::open(); break; }   // (6.3 LAN GAME beside HOW TO PLAY)
        if (k == SDLK_RETURN || k == SDLK_SPACE) { ok(); if (titleSel == 1 && !WEBGAME) { titlePage = 1; brRow = 0; gnt::looked = false; break; } if (WEBGAME) { selMode = 0; exploreMode = false; state = CARSEL; setupCars(false); } else camp::open(true); /* 3.6.10.40 the campaign's map (FREE PLAY there: the old menus); the web game is online only */ } if (k == SDLK_ESCAPE) {
#ifndef __EMSCRIPTEN__
            quit = true;   // (in the browser there is nothing to quit to: the page stays)
#endif
        }
        if (k == SDLK_o) { blip(); nc.error[0] = 0; nc.skipMenus = false; nc.autoReady = false; state = NETJOIN; srvOpen(); }
        break;
    case CARSEL:
        if (k == SDLK_LEFT || k == SDLK_RIGHT) { int d = k == SDLK_LEFT ? NCARS - 1 : 1; do selCar = (selCar + d) % NCARS; while (!carOpen(selCar)); blip(); }   // (only the cars you have)
        if (k == SDLK_UP) { selPaint = (selPaint + np - 1) % np; blip(); } if (k == SDLK_DOWN) { selPaint = (selPaint + 1) % np; blip(); }
        player.type = selCar; player.paint = selPaint;
        if (k == SDLK_RETURN) { ok(); if (nc.on) { state = NETLOBBY; if (nc.track >= 0) loadTrack(nc.track); }
            else if (WEBGAME) { nc.error[0] = 0; nc.skipMenus = false; nc.autoReady = false; state = NETJOIN; srvOpen(); }   // (2.9.9.3 the web game is online only: the car, then the lobbies)
            else { state = TRACKSEL; selWeather = weatherOf[selTrack]; } } if (k == SDLK_ESCAPE) { if (nc.on) netLeave(""); else { state = TITLE; setupCars(true); } } break;
    case TRACKSEL:
        if (k == SDLK_UP) { selRow = (selRow + 4) % 5; blip(); } if (k == SDLK_DOWN) { selRow = (selRow + 1) % 5; blip(); }   // (5.0 a fifth row: the course)
        if (k == SDLK_LEFT || k == SDLK_RIGHT) {
            int d = k == SDLK_RIGHT ? 1 : -1; blip();
            if (selRow == 0) { int nt = (int)TRACKS.size(); do selTrack = (selTrack + d + nt) % nt; while (TRACKS[selTrack].deleted); pendingTrack = selTrack; pendingT = 0.2f;   /* (3.6.10.25 0.45 s: a build passed over is now given up at once) */ selWeather = weatherOf[selTrack]; }
            else if (selRow == 1) { selWeather = (selWeather + d + NWX) % NWX; weatherOf[selTrack] = selWeather; writeSave(); }
            else if (selRow == 2) { selMode = (selMode + d + NMODES) % NMODES; if (selMode == 2) selMode = (selMode + d + NMODES) % NMODES; }   // (5.0 no RAMPAGE)
            else if (selRow == 4) { if (W.courses() > 1 && (selMode == 0 || selMode == 4)) { selCourse = (selCourse + d + W.courses()) % W.courses(); W.setCourse(selCourse); } }   // (5.0 the course; the map and length show it)
            else if (selMode != 3) { selLaps = (selLaps - 1 + d + 9) % 9 + 1; saveCfg(); }
        }
#ifdef FCF_EDITOR
        if (delAsk) {   // "DELETE THIS TRACK?": Enter deletes its file, anything else keeps it
            delAsk = false;
            if (k == SDLK_RETURN && selTrack >= NTRACKS && !TRACKS[selTrack].deleted) {
                TrackDef& t = TRACKS[selTrack]; if (!t.file.empty()) std::remove(t.file.c_str()); t.deleted = true; keysGot[selTrack] = 0; saveCfg();
                say("TRACK DELETED", V3(1, 0.5f, 0.3f), 2); int nt = (int)TRACKS.size(); do selTrack = (selTrack + 1) % nt; while (TRACKS[selTrack].deleted);
                pendingTrack = -1; loadTrack(selTrack); selWeather = weatherOf[selTrack];
            } else blip();
            break;
        }
        if ((k == SDLK_DELETE || k == SDLK_BACKSPACE) && selTrack >= NTRACKS) { delAsk = true; blip(); break; }
        if (k == SDLK_F4 || k == SDLK_F6) { ok(); flushPendingTrack(); ed::open(k == SDLK_F6 ? -1 : selTrack, (SDL_GetModState() & KMOD_SHIFT) != 0); break; }
        if (k == SDLK_F7) { ok(); flushPendingTrack(); evx::open(selTrack); break; }   // 2.9.9.9 the track's events (the event editor)   // (2.9.8.4 SHIFT+F4: a copy of a built-in track)
#endif
        if (k == SDLK_RETURN && selMode == 5) { flushPendingTrack(); if (selTrack >= NTRACKS) { say("THE CAREER IS ON THE BUILT-IN TRACKS", SAY_WARN, 2.5f); break; } ok(); career::enter(selTrack); break; }   // 2.9.8.3 the track's garage
        if (k == SDLK_RETURN) { ok(); if (selMode == 3 || selMode == 1 || !bgbuild::raceOnPreview(selTrack)) flushPendingTrack(); else pendingTrack = -1; if (selMode == 3) champBegin(); else startRace(); } if (k == SDLK_ESCAPE) { flushPendingTrack(); state = CARSEL; } break;   // (3.6.4 a race: on the preview, the full map built during the fly-in)
    case GARAGE: career::key(k); break;
    case CAMPMAP: camp::key(k); break;
    case RACE:
        if (lesson::raceKey(k)) break;   // 6.1
        if (k == SDLK_ESCAPE) { state = PAUSED; break; }
        if (career::toGrid && k == SDLK_RETURN) { career::snapToGrid(); break; }   // 2.9.8.3 straight to your grid spot
        if (introT > 0 && (k == SDLK_RETURN || k == SDLK_SPACE || bindHit(B_GAS, sc))) introT = 0;   // skip the fly-in
        if (bindHit(B_CAM, sc) && shdSpectate && br::net) brn::nextWatch();   // (5.0 the battle royale online, watching: the next one standing)
        else if (bindHit(B_CAM, sc) && shdSpectate && showdownOn) { for (int k = 1; k <= NFIGHT; k++) { int i = (shdWatch + k) % NFIGHT; if (fighters[i].alive && (fighters[i].on || !fighters[shdWatch].on)) { shdWatch = i; camInit = false; break; } } }   // watching: on to the next fighter
        else if (bindHit(B_CAM, sc) && !me.on) camMode = (camMode + 1) % 3;
        if (showdownOn && k == SDLK_RETURN) showdownSkip();
        static bool wasOnFoot; wasOnFoot = me.on;   // (5.0 the battle royale: the G that gets you out of the car does not also throw a grenade at your feet)
        br::vehActed = false; if (bindHit(B_EXIT, sc)) { if (liftUse()) br::vehActed = true; else footToggle(); }   // (6.2 a lift's button first)
        if ((k == SDLK_PAGEUP || k == SDLK_PAGEDOWN) && liftPick(k == SDLK_PAGEUP ? 1 : -1)) break;   // (6.2 the floor, in its cab)
        if (bindHit(B_WEAPON, sc)) { if (jet::isRiding()) jet::holster(); else lastGunToggle(); }   // (3.6.10.33 on the jetski Q draws and holsters)   // (2.7: Q is the quick toggle; the wheel and 1-5 pick)
        if (me.on && k >= SDLK_1 && k < SDLK_1 + NGSLOT) slotGun((int)(k - SDLK_1) + 1);
        if (wasOnFoot && me.on && k == SDLK_g && !br::vehActed) throwGrenade(); if (wasOnFoot && me.on && k == SDLK_1 + 6) tapMed(); if (wasOnFoot && me.on && k == SDLK_h) tapGoggles();   // (6.2.2 H the goggles; which shoulder is on the Options page)
        if (wasOnFoot && me.on && me.alive && k == SDLK_b && me.strikes > 0) kit::call(me, footAdsK > 0.3f || len(footAimPt - me.pos) < 400 ? footAimPt : me.pos + yawDir(footYaw) * 60);   // (5.7.0 B calls the airstrike where you aim)   // (2.9.9.29 on foot: G throws a grenade, H moves you to the other side of the screen)
        if (me.on && me.alive && bindHit(B_RELOAD, sc)) reloadMe();   // on foot R reloads; in the car it is still BACK ON TRACK
        else if (bindHit(B_RESET, sc)) doReset();
        if (bindHit(B_ITEM, sc) && !me.on) useItem(); if (bindHit(B_ITEMSEL, sc) && !me.on) switchItem();   // 2.9.8.3 the shield or ghost you hold
        if (bindHit(B_FIRE, sc) && !me.on) fireRocket(); break;
#ifdef FCF_EDITOR
    case EDIT: ed::key(k); break;
#endif
    case PAUSED:
        if (k == SDLK_ESCAPE || k == SDLK_RETURN) state = RACE;
        if (bindHit(B_RESET, sc)) {
            state = RACE;
            doReset();
        }
        if (k == SDLK_q && br::on && br::net) { writeSave(); brn::leave(""); break; }   // (online: off the server)
        if (k == SDLK_q && br::on) { writeSave(); br::stop(); footReset(); state = TITLE; setupCars(false); break; }   // (Pub Dick's BG: back to the title)
        if (k == SDLK_q && lessonOn) { lesson::finish(false); break; }
        if (k == SDLK_q) {
            writeSave();
            if (netRace) netLeave("");
            else if (secret::on) {
                secret::comeBack();
                state = TITLE;
                setupCars(false);
            } else if (camp::backFromPause()) {   // 3.6.10.40 quitting a campaign event: back to the map
            } else if (career::on) career::openGarage();   // 2.9.8.3 quitting a career race: back to its garage
            else {
                champOn = champDone = false;
                state = TRACKSEL;
                setupCars(false);
            }
        }
        break;
    case RESULTS:
        if (br::on && br::net) {   // (online: back to the lobby for the next drop, or off the server)
            if (resultsT > 2.5f && k == SDLK_RETURN) { ok(); br::stop(); footReset(); shdSpectate = false; for (auto& f : fighters) f.remote = false; state = brn::on ? NETLOBBY : TITLE; if (!brn::on) setupCars(false); }
            else if (resultsT > 2.5f && k == SDLK_ESCAPE) { ok(); brn::leave(""); }
            break; }
        if (br::on) { if (resultsT > 2.5f && k == SDLK_RETURN) { ok(); if (br::mode == 1) br::startDom(); else if (br::duos) br::startDuos(); else br::start(); } else if (resultsT > 2.5f && k == SDLK_ESCAPE) { ok(); br::stop(); footReset(); state = TITLE; setupCars(false); } break; }
        if (netRace) {
            if (k == SDLK_ESCAPE) netLeave("");
        } else if ((k == SDLK_RETURN || k == SDLK_ESCAPE) && resultsT > 1) {
            if (camp::backFromResults()) { ok(); return; }   // 3.6.10.40 a campaign event: back to the map
            if (k == SDLK_RETURN && !champOn && roamAfterOk()) { ok(); roamAfter(); return; }
            if (career::on && k == SDLK_ESCAPE) { ok(); career::openGarage(); return; }   // 2.9.8.3 back to the garage   // 2.9.3 ENTER: the race's world carries on as roam; ESC: the menus
            if (champOn) champAdvance(k == SDLK_ESCAPE);
            else if (secret::on) {
                secret::comeBack();
                state = TITLE;
                setupCars(false);
            } else {
                state = TRACKSEL;
                setupCars(false);
            }
        }
        break;
    case NETJOIN:
        if (lan::key(k)) break;   // (6.3 the LAN pages)
        if (brn::on) { if (k == SDLK_ESCAPE) brn::close(""); break; }   // (5.0 joining a battle royale server)
        if (nc.on) { if (k == SDLK_ESCAPE) netClose(""); break; }                       // connecting: Esc gives up
        if (srvMode != 0 && padUI && !touchOn) {                                        // with a controller: the letter grid
            if (k == SDLK_UP) { oskY = (oskY + 4) % 5; blip(); break; } if (k == SDLK_DOWN) { oskY = (oskY + 1) % 5; blip(); break; }
            int cols = oskY == 4 ? 3 : 10; oskX = std::min(oskX, cols - 1);
            if (k == SDLK_LEFT) { oskX = (oskX + cols - 1) % cols; blip(); break; } if (k == SDLK_RIGHT) { oskX = (oskX + 1) % cols; blip(); break; }
            if (k == SDLK_RETURN && oskY < 4) { char c[2] = { OSK_ROWS[oskY][oskX], 0 }; srvType(c); blip(); break; }
            if (k == SDLK_RETURN && oskY == 4 && oskX == 0) { srvType(" "); blip(); break; }
            if (k == SDLK_RETURN && oskY == 4 && oskX == 1) k = SDLK_BACKSPACE;   // DEL; DONE falls through as Enter
        }
        if (srvMode != 0) {                                                             // typing an address or our name
            char* f = srvMode == 1 ? srvNew : nc.name; size_t n = strlen(f);
            if (k == SDLK_BACKSPACE && n) f[n - 1] = 0;
            if (k == SDLK_ESCAPE) { plat::textInput(false); srvMode = 0; }
            if (k == SDLK_RETURN) {
                plat::textInput(false); ok();
                if (srvMode == 1 && srvNew[0]) { srvAdd(srvNew); for (size_t i = 0; i < servers.size(); i++) if (servers[i].host == srvNew) { srvSel = (int)i; srvLookup(servers[i]); } }
                if (!nc.name[0]) snprintf(nc.name, sizeof nc.name, "PLAYER"); srvMode = 0; saveCfg();
            }
            break;
        }
        if (k == SDLK_ESCAPE) { srvClose(); saveCfg(); state = TITLE; break; }
        if (k == SDLK_UP && !servers.empty()) { srvSel = (srvSel + (int)servers.size() - 1) % (int)servers.size(); blip(); } if (k == SDLK_DOWN && !servers.empty()) { srvSel = (srvSel + 1) % (int)servers.size(); blip(); }
        if (k == SDLK_a && servers.size() < MAX_SERVERS) { srvMode = 1; srvNew[0] = 0; srvSkipText = true; oskX = oskY = 0; plat::textInput(true); blip(); }
        if (k == SDLK_n) { srvMode = 2; srvSkipText = true; oskX = oskY = 0; plat::textInput(true); blip(); }
        if (k == SDLK_r) { for (auto& e : servers) srvLookup(e); blip(); }
        if (k == SDLK_DELETE && !servers.empty()) { servers.erase(servers.begin() + srvSel); if (srvSel >= (int)servers.size()) srvSel = std::max(0, (int)servers.size() - 1); saveCfg(); blip(); }
        if (k == SDLK_RETURN && !servers.empty()) { ok(); snprintf(nc.host, sizeof nc.host, "%s", servers[srvSel].host.c_str()); if (!nc.name[0]) snprintf(nc.name, sizeof nc.name, "PLAYER"); saveCfg(); if (servers[srvSel].st == 2 && servers[srvSel].info.laps >= 100) { brn::error[0] = 0; brn::connect(servers[srvSel].host.c_str()); } else netConnect(); }   // (5.0 a battle royale or domination server: its own side)
        break;
    case NETLOBBY: {
        if (brn::on) { brn::lobbyKey(k); break; }   // (5.0 the battle royale online)
        if (voteOpen() && !voteMine()) {   // someone shared a track: yes (Y, Enter, pad A) or no (N, Esc, pad B)
            if (k == SDLK_y || k == SDLK_RETURN) { nc.voteAnswer = 1; ok(); } else if (k == SDLK_n || k == SDLK_ESCAPE) { nc.voteAnswer = 2; blip(); }
            break;
        }
        std::vector<int> mine = shareList();
        if (shareOpen) {   // the list of our own tracks: pick one to send to the server
            int n = (int)mine.size(); if (n == 0 || k == SDLK_ESCAPE || k == SDLK_t) { shareOpen = false; break; }
            shareSel = ((shareSel % n) + n) % n;
            if (k == SDLK_UP) { shareSel = (shareSel + n - 1) % n; ok(); } if (k == SDLK_DOWN) { shareSel = (shareSel + 1) % n; ok(); }
            if (k == SDLK_RETURN) { shareOpen = false; if (netShareTrack(mine[shareSel])) { ok(); say("SHARING YOUR TRACK", V3(0.5f, 1, 0.6f), 2); } else say("COULD NOT READ THAT TRACK", V3(1, 0.5f, 0.3f), 2); }
            break;
        }
        if (k == SDLK_t && nc.phase == net::LOBBY && !mine.empty()) { shareOpen = true; nc.ready = false; ok(); break; }
        if (k == SDLK_RETURN && nc.phase == net::LOBBY) { nc.ready = !nc.ready; ok(); } if (k == SDLK_ESCAPE) { nc.ready = false; state = CARSEL; } break; }
    }
}

// (tests) tunnel samples where the ground rises inside the tube: across its floor and up its walls, the ground (as drawn)
// must stay under the arch everywhere
static int tubeDirt() {
    int bad = 0; if (!W.hasTunnel()) return 0;
    for (int i = 0; i < W.n; i++) { if (!W.inTun(i)) continue; const TS& t = W.ts[i]; bool b = false;
        for (float x = -TUBE_W + 0.2f; x <= TUBE_W - 0.2f; x += 0.6f) {
            float c = clampf(x / TUBE_W, -1, 1), arch = TUBE_SILL + (TUBE_TOP - TUBE_SILL) * sqrtf(1 - c * c);
            V3 q(t.x + t.tz * x, 0, t.z - t.tx * x); if (W.sampleTri(W.hr, q.x, q.z) > t.y + std::min(arch, 1.2f) - 0.05f) b = true; }
        if (b) bad++; }
    return bad;
}
static void printJSON(FILE* o) {
    std::string srvStr; for (auto& e : servers) { char t[200]; snprintf(t, sizeof t, "%s%s|%d|%d|%d|%.20s", srvStr.empty() ? "" : ";", e.host.c_str(), e.st, e.st == 2 ? e.info.count : -1, e.st == 2 ? e.info.track : -1, e.st == 2 ? e.info.name : ""); srvStr += t; }   // host|status|players|track|name
    std::string tbStr; if (touchOn) { touchLayout(); for (auto& t : tbtn) { if (!tbStr.empty()) tbStr += ","; tbStr += t.label; } }
    std::string fStr; for (int fi = 0; fi < NFIGHT; fi++) { const Fighter& f = fighters[fi]; char t[64]; snprintf(t, sizeof t, "%s%d|%d|%.0f|%d|%d|%d", fStr.empty() ? "" : ";", (int)f.on, (int)f.alive, f.hp, f.gun, f.kills, f.place); fStr += t; }   // on|alive|hp|gun|kills|place for each fighter
    float aiMinHp = -1; for (auto& a : ai) if (!a.dead && (aiMinHp < 0 || a.hp < aiMinHp)) aiMinHp = a.hp;
    float remoteMoved = nc.maxMoved; std::string bindStr; for (int i = 0; i < NBIND; i++) { char t[32]; snprintf(t, sizeof t, "%s%d,%d", i ? ";" : "", binds[i][0], binds[i][1]); bindStr += t; }
    int branchBlocked = 0;   // samples of the alternate route with a building or wall within its width (should be none)
    for (const World::Branch& br : W.brs) for (const TS& b : br.ts) for (auto& bx : W.boxes) { float dx = b.x - bx.cx, dz = b.z - bx.cz, r = BRANCH_W + std::max(bx.hx, bx.hz); if (dx * dx + dz * dz < r * r) { branchBlocked++; break; } }
    float mechClear[2] = { mech::on && mech::planN ? mech::routeClearance(0) : 0, mech::on && mech::planN ? mech::routeClearance(1) : 0 };   // how near each route passes a building
    int onBrNow = -1; float loopNow = W.loopPos(player.pos.x, player.pos.z, player.pos.y, &onBrNow);
    { std::string fp; for (int fi = 0; fi < NFIGHT; fi++) { const Fighter& f = fighters[fi]; char b[96]; snprintf(b, sizeof b, "%s%.1f,%.1f,%.1f,%d,%d,%.1f", fp.empty() ? "" : ";", f.pos.x, f.pos.y, f.pos.z, (int)f.on, (int)f.alive, flatDist(f.pos, shdSite)); fp += b; }
      fprintf(o, "{\"fpos\":\"%s\",", fp.c_str());
      fprintf(o, "\"site\":[%.1f,%.1f,%.1f],", shdSite.x, shdSite.y, shdSite.z); }
    { std::string sc; for (const World::Branch& br : W.brs) { int blocked = 0; for (const TS& b : br.ts) for (auto& bx : W.boxes) { float dx = b.x - bx.cx, dz = b.z - bx.cz, r = BRANCH_W + std::max(bx.hx, bx.hz); if (dx * dx + dz * dz < r * r) { blocked++; break; } }
          char b[64]; snprintf(b, sizeof b, "%s%d,%d,%.0f,%d", sc.empty() ? "" : ";", br.a, br.b, br.len, blocked); sc += b; }
      fprintf(o, "\"shortcuts\":\"%s\",", sc.c_str());
      fprintf(o, "\"tunnels\":%d,", (int)W.tuns.size());
      fprintf(o, "\"tunnel\":[%d,%d,%d,%d],", W.tunA, W.tunB, W.glassA, W.glassB);
      fprintf(o, "\"inTunnel\":%d,", (int)W.dry(player.pos.x, player.pos.z));
      fprintf(o, "\"tubeDirt\":%d,", tubeDirt()); }
    fprintf(o, "\"keyJingles\":%d,", keyJingles);
#ifdef FCF_EDITOR
    fprintf(o, "\"edPinches\":%d,", edPinches);
    fprintf(o, "\"edTool\":%d,", edToolNow());
    fprintf(o, "\"edTouch\":\"%s\",", edTouchResult.c_str());
#else
    fprintf(o, "\"edPinches\":0,");
    fprintf(o, "\"edTool\":-1,");
    fprintf(o, "\"edTouch\":\"\",");
#endif
    fprintf(o, "\"grassTufts\":%d,", grassTufts());
    fprintf(o, "\"ripples\":%d,", ripple::made);
    fprintf(o, "\"fx\":[%d,%d,%d],", optRings, optMist, optGrass);
    fprintf(o, "\"space\":%d,", (int)W.space);
    fprintf(o, "\"slimeTris\":%d,", W.slimeTris);
    fprintf(o, "\"spaceFalls\":%d,", spaceFalls);
    fprintf(o, "\"spaceLaunches\":%d,", secret::launches);
    fprintf(o, "\"goldUfo\":%d,", (int)W.hasUfo);
    fprintf(o, "\"goldUfoAt\":[%.1f,%.1f,%.1f],", W.ufoAt.x, W.ufoAt.y, W.ufoAt.z);
    fprintf(o, "\"ufoSplashes\":%d,", wfx::splashed);
    fprintf(o, "\"buildingKinds\":[%d,%d,%d,%d,%d,%d,%d],", W.kinds[0], W.kinds[1], W.kinds[2], W.kinds[3], W.kinds[4], W.kinds[5], W.kinds[6]);
    fprintf(o, "\"boxes\":%d,", (int)W.boxes.size());
    fprintf(o, "\"propTris\":%d,", W.propTris);
    fprintf(o, "\"propPc\":%d,", W.propPc);
    fprintf(o, "\"ladders\":[%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%.2f,%d,%.2f,%.2f,%.2f,%.2f],", (int)W.ladders.size(), W.skyWalks, fmv.ladderTops, fmv.climbs, W.ladders.empty() ? 0.0f : W.ladders[0].x, W.ladders.empty() ? 0.0f : W.ladders[0].z, W.ladders.empty() ? 0.0f : W.ladders[0].y0, W.ladders.empty() ? 0.0f : W.ladders[0].nx, W.ladders.empty() ? 0.0f : W.ladders[0].nz, W.ladders.empty() ? 0.0f : W.ladders[0].y1, me.ladder, W.skyWalk0[0], W.skyWalk0[1], W.skyWalk0[2], W.skyWalks ? W.ground(W.skyWalk0[0], W.skyWalk0[2], W.skyWalk0[1] + 1) : 0.0f);   // (and what you stand on there)   // 3.9.4 ladders, boardwalks, hauls over the top, metres climbed; the first ladder: where to stand, its foot, the wall's outward way, its roof; yours
    {   // 3.8.5 the shops you can walk into: how many doors; along the first one's middle from 1.5 m out to 2 m in, 1 m up, how many points are solid (0: you walk in); whether its glass is
        const float* d = W.shopDoor; int blocked = 0; for (int k = 0; k <= 14; k++) { float t = -1.5f + 3.5f * k / 14; if (solidAt(V3(d[0] + d[3] * t, d[1] + 1.0f, d[2] + d[4] * t), false)) blocked++; }
        fprintf(o, "\"shopDoors\":[%d,%d,%d,%.2f,%.2f,%.2f,%.3f,%.3f],", W.shopDoors, W.shopDoors ? blocked : -1, W.shopDoors ? solidAt(V3(d[5], d[6], d[7]), false) : -1, d[0], d[1], d[2], d[3], d[4]); }   // (and the door's middle, the way in)   // 3.8.2 of the props, the PC's shopfronts and real windows (the 360 builds none)
    fprintf(o, "\"shopRooms\":%d,", W.shopRooms);
    fprintf(o, "\"capsMade\":%d,", capsMade);   // 3.7.6 captures saved (F12, three fingers)   // 3.7.3 real shops behind the street-level windows (a PC)
    fprintf(o, "\"shopTris\":%d,", W.shopTris);
    fprintf(o, "\"facade\":[%d,%d,%d],", W.facTris, (int)W.facCells.size(), facDrawn);   // 3.8.0 the façades: triangles, squares, drawn last frame
    fprintf(o, "\"shopSpot\":[%.2f,%.2f,%.2f,%.3f,%.3f],", W.shopSpot[0], W.shopSpot[1], W.shopSpot[2], W.shopSpot[3], W.shopSpot[4]);
    fprintf(o, "\"cannonRounds\":%d,", wfx::rounds);
    fprintf(o, "\"cannonAimErr\":%.1f,", wfx::aimErr);
    fprintf(o, "\"ufos\":%d,", (int)wfx::ufos.size());
    fprintf(o, "\"grassNear\":%d,", grassNear());
    fprintf(o, "\"beachLand\":%d,", W.beachLand());
    fprintf(o, "\"lobHits\":%d,", lobHits);
    fprintf(o, "\"playerCarDrawn\":%d,", (int)playerCarDrawn());
    fprintf(o, "\"camMode\":%d,", camMode);
    fprintf(o, "\"carDmgTaken\":%.1f,", carDmgTaken);
    fprintf(o, "\"carDmgWrecks\":%d,", carDmgWrecks);
    fprintf(o, "\"carRepairs\":%d,", carRepairs);
    fprintf(o, "\"carPerfMin\":%.3f,", carPerfMin);
    fprintf(o, "\"carTopK\":%.3f,", carTopK());
    fprintf(o, "\"incomingSaid\":%d,", incomingSaid);
    fprintf(o, "\"incomingMax\":%d,", incomingMax);
    fprintf(o, "\"incomingFlight\":%.2f,", incomingFlight);
    fprintf(o, "\"saysShown\":%d,", saysShown);
    fprintf(o, "\"saysHeld\":%d,", saysHeld);
    fprintf(o, "\"msg\":\"%s\",", msgT > 0 ? msg : "");
    fprintf(o, "\"leapApexK\":[%.2f,%.2f],", dolphin::apexMin, dolphin::apexMax);
    fprintf(o, "\"leapAir\":[%.2f,%.2f],", dolphin::airMin, dolphin::airMax);
    fprintf(o, "\"leapWetMin\":%.2f,", dolphin::leapWetMin);
    {   // 2.9 enemies that fight back: the snipers' lasers, the landed ones' cover, plating, the showdown bots' cover
        using namespace jetdrop; float mh = 0; for (const M& m : ms) mh = std::max(mh, 60 - m.hp);
        fprintf(o, "\"lasers\":%d,", lasers);
        fprintf(o, "\"laserDodged\":%d,", dodged);
        fprintf(o, "\"laserTones\":%d,", laserTones);
        fprintf(o, "\"minLaser\":%.2f,", minLaser);
        fprintf(o, "\"covers\":%d,", covers);
        fprintf(o, "\"flanks\":%d,", flanks);
        fprintf(o, "\"bursts\":%d,", bursts);
        fprintf(o, "\"miniRounds\":%d,", rounds);
        fprintf(o, "\"miniRoundHits\":%d,", roundHits);
        fprintf(o, "\"coverT\":%.2f,", coverT);
        fprintf(o, "\"openT\":%.2f,", openT);
        fprintf(o, "\"hitsCover\":%d,", hitsCover);
        fprintf(o, "\"hitsOpen\":%d,", hitsOpen);
        fprintf(o, "\"plateHits\":%d,", plateHits);
        fprintf(o, "\"jetMaxDmg\":%.2f,", mh);
        fprintf(o, "\"botCoverT\":%.2f,", botCoverT);
        fprintf(o, "\"botHealRuns\":%d,", botHealRuns);
        V3 jp = ms.empty() ? V3() : ms[0].p; fprintf(o, "\"plateShed\":%.1f,", plateShed);
        fprintf(o, "\"jetDmg\":%.1f,", dmgTaken);
        fprintf(o, "\"jetPos\":[%.1f,%.1f,%.1f],", jp.x, jp.y, jp.z); }
    {   // 2.7 handling: your magazine, what is left to load, the gun's rarity; how long the last reload and swap took; counts. dropRar: kind:rarity of every pick-up lying about
        std::string dr; for (const Drop& d : drops) { char q[16]; snprintf(q, sizeof q, "%s%d:%d", dr.empty() ? "" : ";", d.kind, d.rar); dr += q; }
        std::string rs; for (int k = 0; k < NRAR; k++) { char q[96]; snprintf(q, sizeof q, "%s%s|%.2f,%.2f,%.2f|%.2f|%.2f|%.2f", k ? ";" : "", RAR[k].name, RAR[k].col.x, RAR[k].col.y, RAR[k].col.z, RAR[k].dmg, RAR[k].spread, RAR[k].reload); rs += q; }
        fprintf(o, "\"rarSpec\":\"%s\",", rs.c_str());
        fprintf(o, "\"meMag\":%d,", me.mag[me.gun]);
        fprintf(o, "\"meReserve\":%d,", reserveOf(me, me.gun));
        fprintf(o, "\"meRar\":%d,", me.rar[me.gun]);
        fprintf(o, "\"meReloading\":%d,", (int)(me.reloadT > 0));
        fprintf(o, "\"meSwapT\":%.3f,", me.swapT);
        fprintf(o, "\"reloadTook\":%.3f,", reloadTook);
        fprintf(o, "\"swapTook\":%.3f,", swapTook);
        fprintf(o, "\"reloadsDone\":%d,", reloadsDone);
        fprintf(o, "\"meReloads\":%d,", me.reloads);
        fprintf(o, "\"botReloads\":%d,", botReloads);
        fprintf(o, "\"swapsDone\":%d,", swapsDone);
        fprintf(o, "\"dryClicks\":%d,", dryClicks);
        fprintf(o, "\"botMags\":\"%s\",", [] { static std::string m; m.clear(); for (int i = 1; i < NFIGHT; i++) { char q[24]; snprintf(q, sizeof q, "%s%d/%d", i > 1 ? ";" : "", fighters[i].mag[fighters[i].gun], fighters[i].reloads); m += q; } return m.c_str(); }());
        fprintf(o, "\"dropRar\":\"%s\",", dr.c_str());
    }
    fprintf(o, "\"mgBursts\":%d,", jetdrop::mgBursts);
    fprintf(o, "\"mgRounds\":%d,", jetdrop::mgRounds);
    fprintf(o, "\"mgHits\":%d,", jetdrop::mgHits);
    fprintf(o, "\"pickupsPlaced\":%d,", (int)director::pickups.size());
    fprintf(o, "\"crate0\":[%.1f,%.1f],", crates.empty() ? 0.0f : crates[0].p.x, crates.empty() ? 0.0f : crates[0].p.z);
    fprintf(o, "\"shield0\":[%.1f,%.1f],", nShieldPU ? shieldPU[0].p.x : 0.0f, nShieldPU ? shieldPU[0].p.z : 0.0f);
    fprintf(o, "\"carHp\":%.1f,", player.hp);
    fprintf(o, "\"xp\":%d,", xp);
    fprintf(o, "\"level\":%d,", level());
    fprintf(o, "\"rocketCap\":%d,", rocketCap());
    fprintf(o, "\"xpGot\":%d,", xpGot);
    fprintf(o, "\"heldShields\":%d,", heldShields);
    fprintf(o, "\"heldGhosts\":%d,", heldGhosts);
    fprintf(o, "\"itemSel\":%d,", itemSel);
    fprintf(o, "\"ghostLeft\":%.2f,", ghostT);
    fprintf(o, "\"ghostsUsed\":%d,", ghostsUsed);
    fprintf(o, "\"shieldsUsed\":%d,", shieldsUsed);
    fprintf(o, "\"ghostPUs\":%d,", nGhostPU);
    fprintf(o, "\"playerShield\":%.2f,", player.shield);
    fprintf(o, "\"ghostPasses\":%d,", ghostPasses);
    fprintf(o, "\"carTouches\":%d,", carTouches);
    fprintf(o, "\"ghostPU0\":[%.1f,%.1f],", nGhostPU ? ghostPU[0].p.x : 0.0f, nGhostPU ? ghostPU[0].p.z : 0.0f);
    fprintf(o, "\"shieldPU0\":[%.1f,%.1f],", nShieldPU ? shieldPU[0].p.x : 0.0f, nShieldPU ? shieldPU[0].p.z : 0.0f);
    fprintf(o, "\"introT\":%.2f,", introT);
    { int out = 0, late = 0; for (const Crate& c : crates) (std::max(player.lap, 1) >= c.fromLap ? out : late)++;   // 2.9.8.4 crates out now, and still to come out; each Warden's aim and where it points
      fprintf(o, "\"cratesOut\":%d,", out);
      fprintf(o, "\"cratesLate\":%d,", late);
      fprintf(o, "\"mechAim\":[");
      for (int u = 0; u < mech::count(); u++) { const mech::Unit& m = mech::unit[u]; V3 tg; float err = -1;
          if (director::misfireTo(u, tg)) { V3 mz, md; mech::muzzle(m, mechT, mz, md); V3 w = norm(tg - mz); err = acosf(clampf(dot(w, md), -1, 1)); }
          fprintf(o, "%s[%.2f,%.2f]", u ? "," : "", m.aim, err); }
      fprintf(o, "],"); }
    { fprintf(o, "\"selCar\":%d,", selCar);
    fprintf(o, "\"playerCar\":%d,", player.type);
    fprintf(o, "\"carsOpen\":["); for (int t = 0; t < NCARS; t++) fprintf(o, "%s%d", t ? "," : "", (int)carOpen(t)); fprintf(o, "],"); }   // 2.9.8.6 the added cars: which you have
    fprintf(o, "\"career\":%d,", career::on);
    fprintf(o, "\"careerRace\":%d,", career::cur);
    fprintf(o, "\"toGrid\":%d,", career::toGrid);
    fprintf(o, "\"gridSlot\":%d,", career::slot);
    fprintf(o, "\"gridArrivals\":%d,", career::gridArrivals);
    fprintf(o, "\"parks\":%d,", career::parks);
    fprintf(o, "\"careerQual\":%d,", career::qual[career::track]);
    fprintf(o, "\"careerBest\":[%d,%d,%d,%d,%d],", career::best[career::track][0], career::best[career::track][1], career::best[career::track][2], career::best[career::track][3], career::best[career::track][4]);
    fprintf(o, "\"raceName\":\"%s\",", career::cur >= 0 ? career::defs[career::cur].name.c_str() : "");
    fprintf(o, "\"raceFile\":%d,", director::raceFile);
    fprintf(o, "\"finalPlace\":%d,", finalPlace);
    fprintf(o, "\"steerSens\":%d,", optSteerSens);
    fprintf(o, "\"aimSens\":%d,", optAimSens);
    fprintf(o, "\"touchSteer\":%d,", optTouchSteer);
    fprintf(o, "\"touchWide\":%d,", optTouchWide);
    fprintf(o, "\"events\":%d,", director::firedTotal);
    fprintf(o, "\"eventsLoaded\":%d,", (int)director::evs.size());
    fprintf(o, "\"eventLines\":%d,", (int)director::lines.size());
#ifdef FCF_EDITOR
    fprintf(o, "\"tapeFrame\":%d,", evx::tape::frame);
    fprintf(o, "\"tapeLen\":%d,", (int)evx::tape::ins.size());
    fprintf(o, "\"tapeSeeks\":%d,", evx::tape::seeks);
    fprintf(o, "\"tapeMarks\":%d,", (int)evx::tape::marks.size());
    fprintf(o, "\"tapeErr\":%.4f,", evx::tape::cliErr);
#endif
    fprintf(o, "\"fallen\":%d,", fall::fallenTotal);
    fprintf(o, "\"carLights\":[%d,%d],", yourLights() ? 1 : 0, carHidden ? 1 : 0);   // 6.2.3 your headlights; your car off the road
    { int li = -1; float bd = 1e9f; for (int i = 0; i < (int)W.lots.size(); i++) { float d = hypotf(W.lots[i].x - player.pos.x, W.lots[i].z - player.pos.z); if (d < bd && !fall::fallen(i)) { bd = d; li = i; } } if (li >= 0) { const World::Lot& l = W.lots[li]; fprintf(o, "\"lotNear\":[%.1f,%.1f,%.1f,%.1f,%.2f,%.1f],", l.x, l.z, l.hx, l.hz, l.ang, l.top); } else fprintf(o, "\"lotNear\":[],"); }   // (5.0 the building nearest you: x, z, half sizes, turn, roof)
    fprintf(o, "\"lots\":%d,", (int)W.lots.size());
    fprintf(o, "\"frontRow\":%d,", W.frontN);   // 3.6.10.70 buildings in the rows that face the road
    fprintf(o, "\"leaps\":%d,", dolphin::leaps);
    fprintf(o, "\"dolphinSplashes\":%d,", dolphin::splashesIn);
    fprintf(o, "\"dolphinRings\":%d,", dolphin::ringsOut);
    fprintf(o, "\"podDolphins\":%d,", dolphin::poddies);
    fprintf(o, "\"dolphinsNow\":%d,", (int)dolphin::dols.size());
    fprintf(o, "\"podLeaps\":%d,", dolphin::fromPod);
    fprintf(o, "\"swum\":%.0f,", dolphin::swum);
    fprintf(o, "\"dolphinMinDepth\":%.2f,", dolphin::minDepth);
    fprintf(o, "\"jetDrops\":%d,", jetdrop::drops);
    fprintf(o, "\"jetLanded\":%d,", jetdrop::landed);
    fprintf(o, "\"jetShots\":%d,", jetdrop::shots);
    fprintf(o, "\"wxNow\":%d,", weather);
    fprintf(o, "\"wxTurns\":%d,", director::turns);
    fprintf(o, "\"wxMix\":%.2f,", wxMixK);
    fprintf(o, "\"sea\":%.2f,", seaNow());
    { float sx = NAN, sz = NAN, syaw = 0; for (int a = 0; a < 16 && !std::isfinite(sx); a++) { const float ang = a * 0.3927f; V3 d(sinf(ang), 0, cosf(ang)); bool land = false;   // 5.2.2 tests: a beach to swim from (land, then 2.5 m deep along a ray out from the middle)
          for (float r = 0; r < 740; r += 2) { V3 p = d * r; const float h = W.HW(p.x, p.z); if (h > 0.5f) land = true; else if (land && h < -2.5f) { sx = p.x - d.x * 26; sz = p.z - d.z * 26; syaw = ang; break; } } }
      fprintf(o, "\"seaSwim\":[%d,%d,%.2f,%.2f,%.2f,%.2f],", seaSwims, me.swim ? 1 : 0, std::isfinite(sx) ? sx : 0.0f, std::isfinite(sz) ? sz : 0.0f, syaw, me.pos.y); }
    if (getenv("FCF_COAST")) { int n[3] = {}; float ex[3][3] = {};   // 5.4.0 tests: the coast swum up to, along 96 rays: a beach to wade out of, a ledge to haul onto, too high (each with a spot 6 m out and the way in)
      for (int a = 0; a < 96; a++) { const float ang = a * 0.06545f; V3 d(sinf(ang), 0, cosf(ang)); bool land = false;
        for (float r = 0; r < 1500; r += 1) { V3 p = d * r; const float h = W.HW(p.x, p.z); if (h > 0.5f) land = true; else if (land && h < -SWIM_DEEP - 0.3f) { land = false;
            const float sea = seaY(p.x, p.z, T, W.seaAmp(p.x, p.z)); float prev = -1e9f; int cls = 0;   // (from the deep water back in, 0.25 m at a time)
            for (float b = 0; b < 30; b += 0.25f) { V3 q = p - d * b; const float g = footGround(q, sea + 8); if (g > sea - SWIM_STAND) { cls = prev > -1e8f && g - prev > 0.6f ? (g - sea <= 1.55f ? 1 : 2) : 0; break; } prev = g; }
            if (!n[cls]) { ex[cls][0] = p.x + d.x * 6; ex[cls][1] = p.z + d.z * 6; ex[cls][2] = atan2f(-d.x, -d.z); } n[cls]++; } } }
      { int nl = 0; float lx = 0, lz = 0, lnx = 0, lnz = 0; for (const Ladder& L : W.ladders) if (L.y0 < -0.5f) { if (!nl) { lx = L.x; lz = L.z; lnx = L.nx; lnz = L.nz; } nl++; }
        fprintf(o, "\"swimLadders\":[%d,%.2f,%.2f,%.3f,%.3f],", nl, lx, lz, lnx, lnz); }   // (5.4.0 the piers' swim ladders: how many, the first)
      fprintf(o, "\"coast\":[%d,%d,%d,%.1f,%.1f,%.3f,%.1f,%.1f,%.3f,%.1f,%.1f,%.3f],", n[0], n[1], n[2], ex[0][0], ex[0][1], ex[0][2], ex[1][0], ex[1][1], ex[1][2], ex[2][0], ex[2][1], ex[2][2]); }
    fprintf(o, "\"swim\":[%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%d,%d,%.1f,%d,%.2f],", swimStrokes, swimDives, swimDrowned, swimClimbs, swimBots, swimSplash, swimDeepest, swimUnderT, me.breath, me.swim ? 1 : 0, me.under ? 1 : 0, me.hp, swimRescues, me.swimPitch);   // 5.4.0 strokes, dives, drowning hurts, hauls out, bot-frames swimming, splashes in, deepest, seconds under, breath, swimming, under, health, bots put ashore, the body's tilt
    fprintf(o, "\"pods\":%d,", (int)director::pods.size());
    fprintf(o, "\"drift\":%.0f,", director::drift);
    fprintf(o, "\"eventsFrom\":\"%s\",", director::loadedFrom.c_str());
    fprintf(o, "\"netEventFiles\":%d,", netEventFiles);
    /* (the time only with --buildms: two runs' reports must match) */
    fprintf(o, "\"meOn\":%d,", (int)me.on);
    fprintf(o, "\"meAlive\":%d,", (int)me.alive);
    fprintf(o, "\"meHp\":%.1f,", me.hp);
    fprintf(o, "\"mePos\":[%.1f,%.1f,%.1f],", me.pos.x, me.pos.y, me.pos.z);
    fprintf(o, "\"townDrops\":%d,", townDrops);
    fprintf(o, "\"townGuns\":%d,", townGuns);
    fprintf(o, "\"jetDowned\":%d,", jetdrop::downed);
    fprintf(o, "\"jetNow\":%d,", (int)jetdrop::ms.size());
    fprintf(o, "\"threads\":%d,", jobs::threads());
    fprintf(o, "\"jobRuns\":%d,", jobs::runs);
    fprintf(o, "\"worldBuildMs\":%.1f,", cliBuildMs ? W.buildMs : 0.0f);
    fprintf(o, "\"worldSum\":%u,", W.buildSum);
    fprintf(o, "\"hiddenTracks\":\"%s\",", [] { static std::string h; h.clear(); for (int t = 0; t < (int)TRACKS.size(); t++) if (TRACKS[t].deleted) { if (!h.empty()) h += ","; h += TRACKS[t].name; } return h.c_str(); }());
    fprintf(o, "\"nadesThrown\":%d,", nade::thrown);
    fprintf(o, "\"nadeBooms\":%d,", nade::booms);
    fprintf(o, "\"nadeBounces\":%d,", nade::bounces);
    fprintf(o, "\"meNades\":%d,", me.nades);
    fprintf(o, "\"worldPreview\":%d,", (int)W.preview);
    fprintf(o, "\"fullPending\":%d,", (int)bgbuild::fullPending);
    fprintf(o, "\"detail\":%d,", (int)detailHigh());
    fprintf(o, "\"volFog\":%d,", (int)(detailHigh() && xsdkPasses >= 2));
    fprintf(o, "\"volPassFrames\":%d,", volFrames);
    { std::string g; char b[32]; for (size_t k = 0; k + 1 < cliGroundAt.size(); k += 2) { snprintf(b, sizeof b, "%s%.2f", g.empty() ? "" : ",", W.H(cliGroundAt[k], cliGroundAt[k + 1])); g += b; } fprintf(o, "\"groundAt\":[%s],", g.c_str()); }   // 3.6.10.66 the ground at each --groundat
    fprintf(o, "\"skimT\":%.2f,", jet::skimT);
    { const LakeWaves& L = lakeW; bool fs = L.a3 > L.a2; float kx = fs ? L.kx3 : L.kx2, kz = fs ? L.kz3 : L.kz2; std::string g; char b[48];   // 3.6.10.68 at each --groundat: how much of the rolls (their way now) and the swell is left
      for (size_t k = 0; k + 1 < cliGroundAt.size(); k += 2) { float x = cliGroundAt[k], z = cliGroundAt[k + 1]; snprintf(b, sizeof b, "%s[%.3f,%.3f]", g.empty() ? "" : ",", lakeDepthK(x, z) * lakeCalm(x, z, kx, kz), W.swellShelter(x, z)); g += b; }
      fprintf(o, "\"calmAt\":[%s],", g.c_str()); fprintf(o, "\"rollDir\":[%.3f,%.3f],", kx, kz); }
    fprintf(o, "\"facadeMs\":%.1f,", facadeMs);   // 3.6.10.66 drawing the façades at start (ms)   // 3.6.10.66 seconds your jetski has scraped over shallows   // 3.6.10.66 frames drawn with the volumetric fog pass
    fprintf(o, "\"gunTexVerts\":%d,", detailHigh() ? gun_models_tex::rifle.nv + gun_models_tex::sniper.nv + gun_models_tex::grenade.nv : 0);
    fprintf(o, "\"gunTexMade\":%d,", gtex::made);
    fprintf(o, "\"gpuSkin\":%d,", (int)skin::gpu);
    fprintf(o, "\"gpuSkinDraws\":%d,", skin::gpuDraws);
    fprintf(o, "\"gpuSkinUploads\":%d,", skin::gpuUploads);
    fprintf(o, "\"bearVerts\":%d,", (polar::buildBear(), polar::bearVerts));
    fprintf(o, "\"roofSnipers\":%d,", mini::roofSnipers);
    fprintf(o, "\"footPitch\":%.3f,", footPitch);
    fprintf(o, "\"footCamAbove\":%.2f,", me.on ? footCamAboveNow() : 0.0f);
    fprintf(o, "\"snipes\":%d,", jetdrop::snipes);
    fprintf(o, "\"snipeHits\":%d,", jetdrop::snipeHits);
    fprintf(o, "\"laughs\":%d,", dolphin::laughs);
    fprintf(o, "\"adsK\":%.2f,", footAdsK);
    fprintf(o, "\"aimPt\":[%.1f,%.1f,%.1f],", footAimPt.x, footAimPt.y, footAimPt.z);
    fprintf(o, "\"meAmmoTotal\":%d,", [] { int n = 0; for (int g = 0; g < NGUNS; g++) n += me.ammo[g]; return n; }());
    fprintf(o, "\"drop0\":[%.1f,%.1f,%d],", drops.empty() ? 0.0f : drops[0].p.x, drops.empty() ? 0.0f : drops[0].p.z, drops.empty() ? -1 : drops[0].kind);
    fprintf(o, "\"manic\":%d,", (int)trialMode);
    fprintf(o, "\"manicLaps\":[%s],", [] { static std::string o; o.clear(); char q[24]; for (size_t k = 0; k < trialLaps.size(); k++) { snprintf(q, sizeof q, "%s%.2f", k ? "," : "", trialLaps[k]); o += q; } return o.c_str(); }());
    fprintf(o, "\"manicRecord\":%.2f,", trialRecord);
    fprintf(o, "\"manicNew\":%d,", (int)trialNewRecord);
    fprintf(o, "\"shieldPUs\":%d,", nShieldPU);
    fprintf(o, "\"ammo\":%d,", ammo);
    fprintf(o, "\"crateCount\":%d,", (int)crates.size());
    fprintf(o, "\"headshots\":%d,", headshots);
    fprintf(o, "\"dmgNums\":%d,", dmgNumCount);
    fprintf(o, "\"meBloom\":%.2f,", me.bloom);
    fprintf(o, "\"ghostN\":%d,", (int)ghostBest.size());
    fprintf(o, "\"ghostT\":%.2f,", ghostBestT);
    fprintf(o, "\"aiMoved\":%.1f,", [] { float m = 0; for (int k = 0; k < NAI; k++) m = std::max(m, hypotf(ai[k].pos.x - aiGrid[k].x, ai[k].pos.z - aiGrid[k].z)); return m; }());
    runPoseAudit(); runReloadAudit();
    fprintf(o, "\"fJumps\":%d,", fmv.jumps);
    fprintf(o, "\"fPeak\":%.3f,", fmv.peak);
    fprintf(o, "\"fAirT\":%.3f,", fmv.airT);
    fprintf(o, "\"fLands\":%d,", fmv.lands);
    fprintf(o, "\"fSlides\":%d,", fmv.slides);
    fprintf(o, "\"fSlideDist\":%.2f,", fmv.slideDist);
    fprintf(o, "\"fSlideT\":%.2f,", fmv.slideT);
    fprintf(o, "\"fMantles\":%d,", fmv.mantles);
    fprintf(o, "\"fMantleRise\":%.2f,", fmv.mantleRise);
    fprintf(o, "\"fHeadY\":%.2f,", headY(me));
    fprintf(o, "\"fMinHead\":%.2f,", fmv.minHead);
    fprintf(o, "\"fCrouchK\":%.2f,", me.crouchK);
    fprintf(o, "\"fAir\":%d,", (int)me.air);
    fprintf(o, "\"fGround\":%.2f,", W.ground(me.pos.x, me.pos.z, me.pos.y + 0.6f));
    fprintf(o, "\"poseParts\":%d,", poseAudit.parts);
    fprintf(o, "\"poseTris\":%d,", poseAudit.tris);
    fprintf(o, "\"poseBad\":%d,", poseAudit.bad);
    fprintf(o, "\"scopeK\":%.3f,", scopeK());
    fprintf(o, "\"footCamSide\":%.3f,", footCamSideNow());
    fprintf(o, "\"poseLegTurn\":%.3f,", poseAudit.legTurn);
    fprintf(o, "\"poseHandErr\":%.3f,", poseAudit.handErr);
    fprintf(o, "\"poseChecked\":%d,", poseAudit.checked);
    fprintf(o, "\"magsApart\":%d,", poseAudit.mags);
    fprintf(o, "\"reloadPoses\":%d,", poseAudit.reloads);
    fprintf(o, "\"reloadReach\":%.3f,", poseAudit.reloadReach);
    fprintf(o, "\"reloadBelt\":%.3f,", poseAudit.reloadBelt);
    fprintf(o, "\"reloadWell\":%.3f,", poseAudit.reloadWell);
    fprintf(o, "\"loadingNotices\":%d,", loadingNotices);
    fprintf(o, "\"votesSeen\":%d,", votesSeen);
    fprintf(o, "\"votesPassed\":%d,", votesPassed);
    fprintf(o, "\"kept\":%d,", keptCount);
    fprintf(o, "\"shared\":%d,", sharedCount);
    fprintf(o, "\"autoCutRuns\":%d,", autoCutRuns);
    fprintf(o, "\"autoCutMinY\":%.1f,", autoCutMinY < 1e8f ? autoCutMinY : 99.0f);
    fprintf(o, "\"minis\":%d,", mini::alive());
    fprintf(o, "\"miniSpawned\":%d,", mini::spawned);
    fprintf(o, "\"miniKilled\":%d,", mini::killed);
    fprintf(o, "\"miniRams\":%d,", mini::rams);
    fprintf(o, "\"roamFeet\":%d,", (int)std::count_if(roamPeople, roamPeople + net::MAXP, [](const Fighter& f) { return f.on; }));
    fprintf(o, "\"remoteMinis\":%d,", (int)std::count_if(fighters + 1, fighters + NFIGHT, [](const Fighter& f) { return f.on && f.mini && f.remote && f.alive; }));
    fprintf(o, "\"netTrackId\":%d,", (int)nc.trackId);
    fprintf(o, "\"keysGot\":%u,", keysGot[W.id]);
    fprintf(o, "\"jumps\":%d,", (int)W.def->jumps.size() / 5);
    fprintf(o, "\"miniPenalties\":%d,", mini::penalties);
    fprintf(o, "\"miniJets\":%d,", mini::jets);
    fprintf(o, "\"miniRockets\":%d,", mini::rocketsFired);
    fprintf(o, "\"roamFlowers\":%d,", roamFlowers);
    fprintf(o, "\"level\":%d,", mini::level());
    fprintf(o, "\"blooms\":%d,", (int)mini::blooms.size());
    fprintf(o, "\"miniPos\":[%.1f,%.1f,%.1f,%.2f],", fighters[1].pos.x, fighters[1].pos.y, fighters[1].pos.z, fighters[1].yaw);
    fprintf(o, "\"carHp\":%.1f,", player.hp);
    fprintf(o, "\"footHp\":%.1f,", me.on ? me.hp : -1.0f);
    fprintf(o, "\"footMaxHp\":%.0f,", footMaxHp);
    fprintf(o, "\"ufoWrecks\":%d,", (int)wfx::wrecks.size());
    fprintf(o, "\"ufoOnRoad\":%d,", (int)std::count_if(wfx::wrecks.begin(), wfx::wrecks.end(), [](const wfx::UWreck& w) { return w.road; }));
    fprintf(o, "\"flowers\":%d,", (int)wfx::flowers.size());
    fprintf(o, "\"wardenDiscs\":%d,", (int)W.discs.size());
    fprintf(o, "\"ringDeaths\":%d,", shdRingDeaths);
    fprintf(o, "\"mech\":[%.1f,%.1f,%.1f,%.3f,%d,%.2f],", mech::unit[0].at.x, mech::unit[0].at.y, mech::unit[0].at.z, mech::unit[0].yaw, mech::tris, mech::unit[0].gait);
    fprintf(o, "\"mechRoad\":%.1f,", W.RD(mech::unit[0].at.x, mech::unit[0].at.z));
    fprintf(o, "\"mech2\":[%.1f,%.1f,%.1f],", mech::unit[1].at.x, mech::unit[1].at.y, mech::unit[1].at.z);
    fprintf(o, "\"mech2Road\":%.1f,", W.RD(mech::unit[1].at.x, mech::unit[1].at.z));
    fprintf(o, "\"mechs\":%d,", mech::count());
    fprintf(o, "\"mechFootErr\":%.3f,", tm.mechFootErr);
    fprintf(o, "\"routeClear\":[%.1f,%.1f],", mechClear[0], mechClear[1]);
    fprintf(o, "\"stomps\":%d,", tm.stomps);
    fprintf(o, "\"branchLen\":%.1f,", (W.hasBranch() ? W.brs[0].len : 0.0f));
    fprintf(o, "\"branchA\":%d,", (W.hasBranch() ? W.brs[0].a : -1));
    fprintf(o, "\"branchB\":%d,", (W.hasBranch() ? W.brs[0].b : -1));
    fprintf(o, "\"branchBlocked\":%d,", branchBlocked);
    fprintf(o, "\"aiBranch\":%d,", tm.aiBranch);
    fprintf(o, "\"shieldX\":%.1f,", nShieldPU ? shieldPU[0].p.x : 0.0f);
    fprintf(o, "\"shieldZ\":%.1f,", nShieldPU ? shieldPU[0].p.z : 0.0f);
    fprintf(o, "\"shieldT\":%.2f,", player.shield);
    fprintf(o, "\"shields\":%d,", tm.shields);
    fprintf(o, "\"shieldSaves\":%d,", tm.shieldSaves);
    fprintf(o, "\"shieldsUp\":%d,", (int)(nShieldPU > 0 && puHere(shieldPU[0])) + (int)(nShieldPU > 1 && puHere(shieldPU[1])));
    fprintf(o, "\"aiShields\":%d,", tm.aiShields);
    fprintf(o, "\"aiShieldSaves\":%d,", tm.aiShieldSaves);
    fprintf(o, "\"aiCrates\":%d,", tm.aiCrates);
    fprintf(o, "\"aiRocketsFired\":%d,", tm.aiRocketsFired);
    fprintf(o, "\"aiRocketHits\":%d,", tm.aiRocketHits);
    fprintf(o, "\"rocketsAtMe\":%d,", tm.rocketsAtMe);
    fprintf(o, "\"bumps\":%d,", tm.bumps);
    fprintf(o, "\"maxShove\":%.2f,", tm.maxShove);
    fprintf(o, "\"maxWob\":%.2f,", tm.maxWob);
    fprintf(o, "\"onBranch\":%d,", onBrNow);
    fprintf(o, "\"loopPos\":%.1f,", loopNow);
    if (const char* e = getenv("FCF_TRACK_AT")) { float at = (float)atof(e); int n = (int)W.ts.size(); float acc = 0; int k = 0; for (; k + 1 < n && acc < at; k++) acc += hypotf(W.ts[k + 1].x - W.ts[k].x, W.ts[k + 1].z - W.ts[k].z);   // (4.3 the track audit: the road around a distance along the lap)
        fprintf(o, "\"trackAt\":["); for (int q = -6; q <= 6; q++) { const TS& t = W.ts[((k + q * 4) % n + n) % n]; fprintf(o, "%s[%.0f,%.0f,%.1f,%.4f,%d,%d,%.1f]", q > -6 ? "," : "", t.x, t.z, t.y, t.curv, (int)t.br, (int)t.tun, W.H(t.x, t.z)); } fprintf(o, "],"); }
    { fprintf(o, "\"seaRamps\":["); int k = 0; for (const Ramp& r : W.ramps) if (r.sea && k < 12) fprintf(o, "%s[%.1f,%.1f,%.2f,%.2f,%.2f,%.1f]", k++ ? "," : "", r.x, r.z, r.base, r.rise, W.H(r.x, r.z), r.len); fprintf(o, "],"); }   // (4.2 a water track's jumps: where, foot, rise, the ground under its foot, length)
    fprintf(o, "\"trouble\":["); for (size_t i = 0; i + 2 < g_trouble.size(); i += 3) fprintf(o, "%s[%.0f,%d,%.1f]", i ? "," : "", g_trouble[i], (int)g_trouble[i + 1], g_trouble[i + 2]); fprintf(o, "],");   // (4.2 the track audit)
    fprintf(o, "\"maxWrongT\":%.2f,", tm.maxWrongT);
    fprintf(o, "\"track\":%d,", W.id);
    fprintf(o, "\"car\":%d,", player.type);
    fprintf(o, "\"weather\":%d,", weather);
    fprintf(o, "\"x\":%.2f,", player.pos.x);
    fprintf(o, "\"y\":%.2f,", player.pos.y);
    fprintf(o, "\"z\":%.2f,", player.pos.z);
    fprintf(o, "\"yaw\":%.3f,", player.yaw);
    fprintf(o, "\"vf\":%.2f,", player.vf);
    fprintf(o, "\"yawRate\":%.3f,", player.yawRate);
    fprintf(o, "\"lap\":%d,", player.lap);
    fprintf(o, "\"cp\":%d,", player.nextCp);
    fprintf(o, "\"trackLen\":%d,", W.n);
    fprintf(o, "\"keys\":%u,", keysGot[W.id]);
    fprintf(o, "\"dead\":%d,", (int)player.dead);
    fprintf(o, "\"place\":%d,", state == RESULTS ? finalPlace : place);
    fprintf(o, "\"timeLeft\":%.1f,", timeLeft);
    fprintf(o, "\"gibs\":%d,", gibCount);
    fprintf(o, "\"splats\":%d,", (int)splats.size());
    fprintf(o, "\"shdOffRoad\":%d,", (int)shdOffRoad);
    fprintf(o, "\"siteDist\":%.1f,", showdownOn || shdResult ? flatDist(avatarPos(), shdSite) : -1.0f);
    fprintf(o, "\"mechT\":%.2f,", mechT);
    fprintf(o, "\"navWalk\":[%d,%.2f,%.2f,%.2f,%.2f,%d],", (int)navWalkOn, fighters[navWalkSlot].pos.x, fighters[navWalkSlot].pos.y, fighters[navWalkSlot].pos.z, navWalkOn ? len(fighters[navWalkSlot].pos - navWalkGoal) : -1.0f, fighters[navWalkSlot].ladder);   // (4.4 the walker: on, where, how far from the roof goal, on a ladder)
    nav::runTest(); fprintf(o, "\"navTest\":[%.0f,%.0f,%.0f,%.0f,%.2f,%.2f,%.0f],\"botLadders\":%d,", nav::testRes[0], nav::testRes[1], nav::testRes[2], nav::testRes[3], nav::testRes[4], nav::testRes[5], nav::testRes[6], botLadders);   // (3.9.15)
    fprintf(o, "\"navOk\":%d,", (int)nav::ok);
    fprintf(o, "\"barriers\":[%d,%d,%.1f,%.1f,%.1f,%.1f],", W.barPosts, (int)W.bars.size(), barFar, barFarX, barFarZ, barFarS); 
    fprintf(o, "\"barJoins\":[%d,%d],", W.joins, W.strays);
    { std::string fk; char t[64]; for (const auto& b : W.brs) if (!b.ts.empty()) { snprintf(t, sizeof t, "%s[%.0f,%.0f,%.0f,%.0f]", fk.empty() ? "" : ",", b.ts[0].x, b.ts[0].z, b.ts[0].tx * 100, b.ts[0].tz * 100); fk += t; }
      fprintf(o, "\"forks\":[%s],", fk.c_str()); }   // (5.0.2 where each shortcut leaves the road: x, z, its way x100)   // (5.0.2 fence runs' ends joined; stray bits left out)   // (5.0.2 the race's barriers: boards, solid lengths; you from the route now, at the most (as sampled at each report))   // (5.0.2 the race's barriers: boards, solid lengths)
    fprintf(o, "\"navPolys\":%d,", nav::polys);
    fprintf(o, "\"navMs\":%.0f,", nav::buildMs);
    fprintf(o, "\"navQueries\":%d,", nav::queries);
    fprintf(o, "\"navFails\":%d,", nav::fails);
    fprintf(o, "\"strafeOnly\":%d,", (int)footStrafeOnly);
    fprintf(o, "\"footFeel\":[%.3f,%.3f,%.3f,%.3f,%d,%.3f],", ffeel.t90, ffeel.tStop, ffeel.bank, ffeel.stepOff, ffeel.plants, ffeel.arc);   // 3.6.10.64 to nine-tenths of the run (s), to a stop (s), most bank (rad), most step catch-up (m), plants, most arc lag (rad)
    fprintf(o, "\"footSteps\":[%d,%d,%d,%d,%d],", ffeel.steps[0], ffeel.steps[1], ffeel.steps[2], ffeel.steps[3], ffeel.steps[4]);   // your footsteps on each ground: hard, grass, sand, water, metal
    fprintf(o, "\"footDust\":%d,", ffeel.dust);
    fprintf(o, "\"tyreSnd\":[%d,%.3f,%.3f],", (int)tyreSnd[0], tyreSnd[1], tyreSnd[2]);   // 3.6.10.66 the tyres: last surface, loudest roll, hardest squeal
    fprintf(o, "\"carThumps\":%d,", carThumps);
    fprintf(o, "\"carBody\":[%.4f,%.4f,%.3f],", carBodyDive, carBodyRock, player.hbK);   // the deepest dive, the furthest the nose rocked back up past level after it, the handbrake's hold now
    fprintf(o, "\"footPlant\":[%d,%.3f],", footPlants, footPlantMax);   // feet set on the ground drawn (a slope, a kerb), and the most one was lifted (m)
    fprintf(o, "\"footYaw\":%.3f,", footYaw);
    fprintf(o, "\"meYaw\":%.3f,", me.yaw);
    fprintf(o, "\"roamAfters\":%d,", roamAfters);
    fprintf(o, "\"explore\":%d,", (int)exploreMode);
    fprintf(o, "\"aiDmgTaken\":%.0f,", aiDmgTaken);
    fprintf(o, "\"aiDmgWrecks\":%d,", aiDmgWrecks);
    fprintf(o, "\"aiCrashes\":%d,", aiCrashes);
    fprintf(o, "\"aiOffT\":%.1f,", aiOffT);
    fprintf(o, "\"aiPasses\":%d,", aiPasses);
    fprintf(o, "\"aiHeadErr\":%.4f,", aiHeadErrN ? aiHeadErr / aiHeadErrN : 0.0);
    fprintf(o, "\"aiLatMax\":%.2f,", aiLatMax);
    fprintf(o, "\"botWallT\":%.1f,", botWallT);
    fprintf(o, "\"botCarT\":%.1f,", botCarT);
    fprintf(o, "\"botStuck\":%d,", botStuck);
    fprintf(o, "\"driveRoadT\":%.1f,", shdRoadT);
    fprintf(o, "\"driveOffT\":%.1f,", shdOffT);
    fprintf(o, "\"driveTook\":%.2f,", shdDriveTook);
    fprintf(o, "\"driveLate\":%d,", shdLate);
    fprintf(o, "\"prepAt\":%.2f,", shdPrepAt);
    fprintf(o, "\"dropsBack\":%d,", shdBack);
    fprintf(o, "\"selLaps\":%d,", selLaps);
    fprintf(o, "\"raceLaps\":%d,", raceLaps);
    fprintf(o, "\"netShd\":%d,", (int)netShd);
    fprintf(o, "\"netShdCount\":%d,", netShdCount);
    fprintf(o, "\"netSlot\":%d,", netSlot);
    fprintf(o, "\"netHost\":%d,", (int)nc.hosts);
    fprintf(o, "\"netBots\":%d,", netBotsMost);
    fprintf(o, "\"shdSpectate\":%d,", (int)shdSpectate);
    fprintf(o, "\"shdWatch\":%d,", shdWatch);
    fprintf(o, "\"shdPhase\":%d,", (int)shdPhase);
    fprintf(o, "\"shdAlive\":%d,", shdAlive());
    fprintf(o, "\"shdRing\":%.1f,", shdRing);
    fprintf(o, "\"shdPlace\":%d,", me.place);
    fprintf(o, "\"shdWinner\":%d,", shdWinner);
    fprintf(o, "\"shdResult\":%d,", (int)shdResult);
    fprintf(o, "\"drops\":%d,", dropsThere());
    fprintf(o, "\"fighters\":\"%s\",", fStr.c_str());
    fprintf(o, "\"gun\":%d,", me.gun);
    fprintf(o, "\"ammo\":%d,", me.ammo[me.gun]);
    fprintf(o, "\"walkHp\":%.1f,", me.hp);
    fprintf(o, "\"armour\":%.1f,", me.armour);
    fprintf(o, "\"stamina\":%.2f,", me.stamina);
    fprintf(o, "\"rolling\":%d,", (int)(me.rollT > 0));
    fprintf(o, "\"lock\":%d,", me.target);
    fprintf(o, "\"footShots\":%d,", me.shots);
    fprintf(o, "\"footHits\":%d,", me.hits);
    fprintf(o, "\"footPickups\":%d,", footPickups);
    fprintf(o, "\"shells\":%d,", (int)shells.size());
    fprintf(o, "\"aiDead\":%d,", (int)std::count_if(ai, ai + NAI, [](const Car& a) { return a.dead; }));
    fprintf(o, "\"aiMinHp\":%.1f,", aiMinHp);
    fprintf(o, "\"onFoot\":%d,", (int)me.on);
    fprintf(o, "\"walkX\":%.2f,", me.pos.x);
    fprintf(o, "\"walkY\":%.2f,", me.pos.y);
    fprintf(o, "\"walkZ\":%.2f,", me.pos.z);
    fprintf(o, "\"walkYaw\":%.3f,", me.yaw);
    fprintf(o, "\"footYaw\":%.3f,", footYaw);
    fprintf(o, "\"walkSpeed\":%.2f,", me.run);
    fprintf(o, "\"state\":%d,", (int)state);
    q2w::json(o);   // (6.2 "q2water": pools, squares, ways out, steps, pushes, people in, steps waded, rounds in, things in, blasts, awake, highest ever, highest now. "q2liquid": bites, health taken, bots got out, bots turned aside, shots held, rounds spent)
    fprintf(o, "\"gauntletMap\":[\"%s\",%d,%d],", gnt::chosenName().c_str(), gnt::chosen(), gnt::mapNo);   // (5.8.7 the map set on the menu, its number, and the last match's)
    { fprintf(o, "\"courses\":[%d,%d", W.courses(), W.curCourse); for (const World::Course& k : W.crs) fprintf(o, ",%d,%d", k.kind, (int)k.ts.size()); fprintf(o, "],"); }   // (5.0 how many, the one raced, each other's kind and length)
    fprintf(o, "\"campOn\":%d,", (int)camp::on); fprintf(o, "\"campStory\":[%d,%d,%d,%d,%d],", camp::story, camp::page, (int)camp::seen, (int)camp::ended, camp::kills);
    fprintf(o, "\"campAt\":[%d,%d,%d,%d],", camp::sel, camp::row, camp::curD, camp::curE);
    { int dc = 0, wc = 0; for (int j = 0; j < GN && !W.dryMask.empty(); j++) for (int i = 0; i < GN; i++) if (W.dryMask[j * GN + i]) { float x = i * CELL - HALF, z = j * CELL - HALF; if (W.H(x, z) < -0.35f) { dc++; wc += jet::water(x, z) ? 1 : 0; } }
      fprintf(o, "\"skiOverTube\":[%d,%d],", dc, wc); }   // 5.5.4 the tunnel's strip where the sea is over it: grid points, and those the jetski can ride over
    fprintf(o, "\"wallPhoto\":[%d,%.1f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f],", walltex::nMat, walltex::ms, walltex::mat[0], walltex::mat[1], walltex::mat[2], walltex::mat[3], walltex::mat[4], walltex::alt[0], walltex::alt[1], walltex::alt[2], walltex::alt[3], walltex::alt[4]);   // 5.5.1 the walls' photographed materials: how many, ms to decode, the one per kind; 5.5.2 then each kind's alternate
    fprintf(o, "\"upg\":[%d,%d,%d,%d,%.3f,%d,%d],", upg::pts, upg::got, upg::gotTotal, upg::bought, aiLevelNow(), upg::stagesOn(selCar), camp::garage ? 1 : 0);   // 5.5.0 points, the last race's, all earned, stages bought, the AI's pace, your car's stages, the garage open
    fprintf(o, "\"campDone\":[%d,%d,%d,%d,%d,%d,%d],", camp::done[0], camp::done[1], camp::done[2], camp::done[3], camp::done[4], camp::done[5], camp::done[6]);
    fprintf(o, "\"campEvents\":%d,", camp::events);
    fprintf(o, "\"campTaken\":%d,", camp::taken);
    fprintf(o, "\"campTracks\":[%d,%d,%d,%d,%d,%d,%d],", camp::trackOf(0), camp::trackOf(1), camp::trackOf(2), camp::trackOf(3), camp::trackOf(4), camp::trackOf(5), -2);
    fprintf(o, "\"miniKilled\":%d,", mini::killed);
    fprintf(o, "\"finished\":%d,", (int)(state == RESULTS && !timeUp));
    fprintf(o, "\"timeUp\":%d,", (int)timeUp);
    fprintf(o, "\"raceT\":%.2f,", raceT);
    fprintf(o, "\"bestLap\":%.2f,", bestLapRace);
    fprintf(o, "\"maxAir\":%.2f,", maxAir);
    fprintf(o, "\"bigAirs\":%d,", tm.bigAirs);
    fprintf(o, "\"marks\":%d,", (int)(marks.size() / 66));
    fprintf(o, "\"wrecks\":%d,", tm.wrecks);
    fprintf(o, "\"sinks\":%d,", tm.sinks);
    fprintf(o, "\"camOffAxis\":%d,", tm.camOffAxis);
    fprintf(o, "\"maxBeta\":%.3f,", tm.maxBeta);
    fprintf(o, "\"maxSlipF\":%.3f,", tm.maxSlipF);
    fprintf(o, "\"maxSlipR\":%.3f,", tm.maxSlipR);
    fprintf(o, "\"maxSpeed\":%.2f,", tm.maxSpeed);
    fprintf(o, "\"maxYawRate\":%.3f,", tm.maxYawRate);
    fprintf(o, "\"nitro\":%.3f,", player.nitro);
    fprintf(o, "\"minNitro\":%.3f,", tm.minNitro);
    fprintf(o, "\"boostT\":%.2f,", tm.boostT);
    fprintf(o, "\"boosts\":%d,", tm.boosts);
    fprintf(o, "\"rockets\":%d,", ammo);
    fprintf(o, "\"rocketsFired\":%d,", tm.rocketsFired);
    fprintf(o, "\"rocketHits\":%d,", tm.rocketHits);
    fprintf(o, "\"pickups\":%d,", tm.pickups);
    fprintf(o, "\"resets\":%d,", tm.resets);
    fprintf(o, "\"acoustics\":[%d,%.2f,%.2f,%.3f,%.2f,%.0f,%.1f,%.0f],", acou.kind, acou.wet, acou.t60, acou.echoT, acou.echoG, acouRays[0], acouRays[1], acouRays[2]);   // (4.4 the place: kind, wet, t60, echo delay, echo gain, walls hit, their distance, a roof)
    fprintf(o, "\"sndOccluded\":%d,", sndOccluded);
    if (const char* e = getenv("FCF_SOLID_AT")) { float x, y, z; if (sscanf(e, "%f %f %f", &x, &y, &z) == 3) { fprintf(o, "\"solidAt\":["); for (int k = 0; k < 8; k++) fprintf(o, "%s%d", k ? "," : "", solidAt(V3(x + k * 0.25f, y, z), true)); fprintf(o, "],"); if (getenv("FCF_SOLID_TRIS")) W.ctNear(x - 0.6f, z - 0.6f, x + 0.6f, z + 0.6f, [&](const World::CTri& q) { if (q.y1 > y - 0.4f && q.y0 < y + 0.6f && std::max({ q.a.x, q.b.x, q.c.x }) > x - 0.6f && std::min({ q.a.x, q.b.x, q.c.x }) < x + 0.6f && std::max({ q.a.z, q.b.z, q.c.z }) > z - 0.6f && std::min({ q.a.z, q.b.z, q.c.z }) < z + 0.6f) fprintf(stderr, "tri (%.2f %.2f %.2f) (%.2f %.2f %.2f) (%.2f %.2f %.2f)\n", q.a.x, q.a.y, q.a.z, q.b.x, q.b.y, q.b.z, q.c.x, q.c.y, q.c.z); }); } }   // (4.4 tests: what is solid along +x from there)
#ifndef FCF_GFX_XSDK
    { float mx = 0, sky = 0; for (int i = 0; i < g_probeN * 24; i++) { mx = std::max(mx, g_probe[i * 4] + g_probe[i * 4 + 1] + g_probe[i * 4 + 2]); sky = std::max(sky, g_probe[i * 4 + 3]); } fprintf(o, "\"probes\":[%d,%.3f,%.3f],", g_probeN * 4, mx, sky); }   // (4.4 the rooms' light probes near the camera: how many, the brightest bounce, the most sky)
#endif
    { fprintf(o, "\"walkIns\":[%d,%d", W.walkInRooms[0], W.walkInRooms[1]); for (int q = 0; q < 6; q++) fprintf(o, ",%.2f", W.walkIns.size() >= 6 ? W.walkIns[q] : 0.0f); fprintf(o, "],"); }   // (4.4 lobbies, halls, the first one's doorway x y z, way in x z, kind)
    fprintf(o, "\"walkInWorst\":%.3f,", W.walkInWorst);
    if (getenv("FCF_TOWERS_ALL")) { fprintf(o, "\"towersAll\":["); for (size_t k = 0; k < W.twrs.size(); k++) { const World::Tower& t = W.twrs[k]; fprintf(o, "%s[%.2f,%.2f,%.2f,%.3f,%.3f,%d,%.1f,%.1f,%d,%d,%d,%.1f]", k ? "," : "", t.O.x, t.fy, t.O.z, -t.n.x, -t.n.z, t.N, t.A, t.D, t.look, t.shop, t.up[0], t.in[1]); } fprintf(o, "],"); }   // (6.1 tests: every tower: door x y z, way in, storeys, half width, depth, look, a shop, its first step)
    if (getenv("FCF_WALKINS_ALL")) { fprintf(o, "\"walkInsAll\":["); for (size_t q = 0; q < W.walkIns.size(); q++) fprintf(o, "%s%.2f", q ? "," : "", W.walkIns[q]); fprintf(o, "],"); }   // (4.5 tests: every doorway)
    { int gr = 0; for (size_t q = 0; q + 11 <= W.zones.size(); q += 11) { const float* Z = &W.zones[q]; for (float u = -Z[3] + 0.2f; u < Z[3]; u += 0.5f) for (float v = -Z[4] + 0.2f; v < Z[4]; v += 0.5f) { V3 c; float y; if (W.grassAt(Z[0] + Z[7] * u + Z[9] * v, Z[2] + Z[8] * u + Z[10] * v, c, y)) gr++; } } fprintf(o, "\"roomGrass\":%d,", gr); }   // (4.5 places in a room where grass would grow: none)
    { int hall = -1; for (size_t q = 0; q + 6 <= W.walkIns.size(); q += 6) if (W.walkIns[q + 5] > 0.5f) { hall = (int)q; break; }
      fprintf(o, "\"walkInHall\":["); for (int q = 0; q < 6; q++) fprintf(o, "%s%.2f", q ? "," : "", hall >= 0 ? W.walkIns[hall + q] : 0.0f); fprintf(o, "],"); }
    fprintf(o, "\"engVoices\":%d,", (int)eng::in[0].on + (int)eng::in[1].on + (int)eng::in[2].on + (int)eng::in[3].on);
    fprintf(o, "\"engRpm\":%.2f,", eng::in[0].rpm);
    fprintf(o, "\"desert\":%d,", (int)W.desert());
    fprintf(o, "\"cacti\":%d,", W.cacti);
    fprintf(o, "\"devilsMade\":%d,", dust::made);
    fprintf(o, "\"devilsNow\":%d,", dust::now());
    fprintf(o, "\"devil0\":[%.1f,%.1f,%.1f],", dust::first().x, dust::first().y, dust::first().z);
    fprintf(o, "\"mePos\":[%.2f,%.2f,%.2f],", fighters[0].pos.x, fighters[0].pos.y, fighters[0].pos.z);
    fprintf(o, "\"gunModelTris\":%d,", (gun_models::pistol.ni + gun_models::rifle.ni + gun_models::smg.ni + gun_models::shotgun.ni) / 3);
    fprintf(o, "\"skinBad\":%d,", skinAuditBad());
    fprintf(o, "\"skinStray\":%.4f,", skinAuditStray());
    fprintf(o, "\"skinVerts\":%d,", (skin::build(), (int)skin::bind.size()));
    fprintf(o, "\"skinBlend\":%d,", skin::blended);
    fprintf(o, "\"skinRestErr\":%.5f,", skin::restErr());
    fprintf(o, "\"skinOn\":%d,", (int)skin::on);
    fprintf(o, "\"eyesMade\":%d,", eyes::made);
    fprintf(o, "\"cheat\":[%d,%d,%d,%d,%.0f,%d,%d],", (int)godOn(), me.ammo[G_SNIPER], roamAmmo[G_SNIPER], me.nades, me.armour, me.bag, cv::changed());   // (6.6)
    fprintf(o, "\"eyesNow\":%d,", (int)eyes::eyes.size());
    fprintf(o, "\"eye0\":[%.1f,%.1f,%.1f],", eyes::eyes.empty() ? 0.0f : eyes::eyes[0].p.x, eyes::eyes.empty() ? 0.0f : eyes::eyes[0].p.y, eyes::eyes.empty() ? 0.0f : eyes::eyes[0].p.z);
    fprintf(o, "\"eyesPopped\":%d,", eyes::popped);
    fprintf(o, "\"eyesBumped\":%d,", eyes::bumped);
    fprintf(o, "\"wsimSteps\":%d,", wsim::steps);
    fprintf(o, "\"wsimHits\":%d,", wsim::hits);
    fprintf(o, "\"seaFish\":%d,", seaFishDrawn);
    fprintf(o, "\"underSea\":%d,", (int)underSeaSeen);
    fprintf(o, "\"carTess\":%d,", carTessDrawn);
    fprintf(o, "\"jskiHere\":%d,", (int)jet::have);
    fprintf(o, "\"jskiLicensed\":%d,", (int)jet::fromLicensed);
    fprintf(o, "\"jskiBaked\":%d,", (int)jet::licensedBaked);
    fprintf(o, "\"jskiTris\":%d,", (int)jet::licensed.idx.size() / 3);   // (3.6.10.37 the licensed model built in, not from a models folder)
    fprintf(o, "\"jskiRiding\":%d,", (int)jet::riding);
    fprintf(o, "\"jskiRides\":%d,", jet::rides);
    fprintf(o, "\"jskiTop\":%.1f,", jet::topSpeed);
    fprintf(o, "\"jskiTravel\":%.0f,", jet::travelled);
    fprintf(o, "\"jskiBeach\":%d,", jet::beachings);
    fprintf(o, "\"jcBuoys\":%d,", (int)jet::course::buoys.size());
    fprintf(o, "\"jcLen\":%.0f,", jet::course::total);
    fprintf(o, "\"jcLap\":%d,", jet::course::lap);
    fprintf(o, "\"jcLaps\":%d,", jet::course::laps);
    fprintf(o, "\"jcFinishes\":%d,", jet::course::finishes);
    fprintf(o, "\"jcOuts\":%d,", jet::course::outs);
    fprintf(o, "\"jcRunning\":%d,", (int)jet::course::running);
    fprintf(o, "\"jcBest\":%.2f,", jet::course::best);
    fprintf(o, "\"jcBestLap\":%.2f,", jet::course::bestLap);
    fprintf(o, "\"jcShown\":%d,", (int)jet::course::shown);
    fprintf(o, "\"jcCounts\":%d,", jet::course::counts);
    fprintf(o, "\"jcFalse\":%d,", jet::course::falseStarts);
    fprintf(o, "\"lakeAmp\":%.2f,", jet::lake::now());
    fprintf(o, "\"lakeSets\":%d,", jet::lake::sets);
    fprintf(o, "\"jskiAirs\":%d,", jet::airs);
    fprintf(o, "\"jskiMaxAir\":%.2f,", jet::maxAirT);
    fprintf(o, "\"jskiWobble\":%.2f,", jet::wobble);
    fprintf(o, "\"jskiFollow\":%.2f,", jet::follow.r());
    fprintf(o, "\"jskiWaterPitch\":%.3f,", jet::follow.rmsA());
    fprintf(o, "\"jskiHullPitch\":%.3f,", jet::follow.rmsB());
    fprintf(o, "\"jskiLean\":%.2f,", jet::lean.r());
    fprintf(o, "\"jskiLeanErr\":%.3f,", jet::leanErr());
    fprintf(o, "\"jskiLandings\":%d,", jet::landings);
    fprintf(o, "\"jskiClean\":%d,", jet::cleanLandings);
    fprintf(o, "\"jskiStuffs\":%d,", jet::stuffs);
    fprintf(o, "\"jskiWipeouts\":%d,", jet::wipeouts);
    fprintf(o, "\"jskiCfg\":%d,", jet::hull::cfgRead);
    fprintf(o, "\"jskiYawMax\":%.2f,", jet::yawMax);
    fprintf(o, "\"jskiGunOut\":%d,", (int)jet::gunOut());
    fprintf(o, "\"jskiGunShots\":%d,", jet::gunShots);
    fprintf(o, "\"jskiHolsters\":%d,", jet::holsters);
    fprintf(o, "\"jskiAimRel\":%.2f,", me.rideAimRel);
    fprintf(o, "\"jskiHandErr\":%.3f,", jet::gunOut() ? poseOf(me).handErr : 0.0f);
    fprintf(o, "\"jskiOneHand\":%d,", jet::gunOut() ? (int)poseOf(me).oneHand : 0);
    fprintf(o, "\"jskiCfgSkipped\":%d,", jet::hull::cfgSkipped);
    fprintf(o, "\"jskiPos\":[%.1f,%.1f,%.1f],", jet::pos.x, jet::pos.y, jet::pos.z);
    fprintf(o, "\"jskiYaw\":%.3f,", jet::yaw);
    fprintf(o, "\"wakePts\":%d,", wake::made);
    fprintf(o, "\"mmOn\":%d,", (int)marine::on());
    fprintf(o, "\"mmRespawns\":%d,", marine::respawns);
    { V3 pp; float py; bool h = marine::parked(pp, py); fprintf(o, "\"mmPark\":[%d,%.1f,%.1f,%.1f,%.1f],", (int)h, pp.x, pp.y, pp.z, h && W.n ? flatDist(pp, V3(W.ts[0].x, 0, W.ts[0].z)) : -1.0f); }
    fprintf(o, "\"mmRiders\":%d,", marine::ridersShown());
    { int n = 0; for (int t = 0; t < wake::TRAILS; t++) n += jet::wakeFar[t]; fprintf(o, "\"mmWakeFar\":%d,", n); }
    fprintf(o, "\"mmSkisDrawn\":[%d,%d],", jet::hiDrawn, jet::loDrawn);
    fprintf(o, "\"mmInCar\":%d,", (int)marine::inCar);
    fprintf(o, "\"rolls\":[%d,%d,%.2f,%.2f,%.0f,%.0f],", jet::lake::rolls, jet::lake::rollKind, lakeW.a2, lakeW.a3, lakeW.d2, lakeW.d3);
    fprintf(o, "\"seaKinds\":[%.0f,%d,%.2f,%.2f],", lakeW.defK, (int)(W.def ? W.def->seas.size() / 4 : 0), lakeW.a0, lakeW.a1);
    fprintf(o, "\"seaJumps\":[%d,%d,%d],", jet::seaDecks, jet::seaLaunches, jet::seaBlocks);   // (3.8.6 and how often yours ran into one from its end or side)
    fprintf(o, "\"airFlowers\":%d,", obj::airFlowers);
    fprintf(o, "\"camThuds\":%d,", camThuds);
    fprintf(o, "\"bldTris\":%d,", W.bldTris);
    fprintf(o, "\"fontW\":[%.2f,%.2f,%.2f],", ui.textW("WWW", 1), ui.textW("III", 1), ui.textW("{A} GO", 1));
    fprintf(o, "\"camMoments\":[%d,%d,%.2f,%.2f],", crashCams, camPulls, camAir, camSlide);
    fprintf(o, "\"camfx\":[%d,%d],", optMB, optDof);
    fprintf(o, "\"facadeLayers\":%d,", facade::layersMade);
    fprintf(o, "\"kit\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d],", opticOn(me), suppressed(me) ? 1 : 0, kit::called, kit::bombs, (int)shotPings.size(), me.streak, me.strikes, kit::thermalFrames, pingsNear, pingsFar, me.bag, kit::swaps);   // 5.7.0 your optic and suppressor, airstrikes called and bombs dropped, gunfire marks, your streak and strikes, frames seen in heat
    fprintf(o, "\"holoView\":%d,", holoViewFrames);
    fprintf(o, "\"goggles\":[%d,%d,%d,%d,%.2f,%.2f,%.2f],", (me.bag & 8) ? 1 : 0, me.goggles ? 1 : 0, kit::irFrames, ualb::stats.goggles, me.pos.x, me.pos.y, me.pos.z);   // 5.8.0 carried, on, frames the cone showed, goggles drawn; where you stand   // 5.7.2 frames the holographic sight was drawn at your eye
    fprintf(o, "\"armour\":[%.0f,%.0f,%.0f,%d,%d,%d,%d],", me.armour, me.helmet, me.pants, me.boots ? 1 : 0, helmetHits, helmetsOff, ualb::gearDrawn);   // 5.6.1 your flak jacket, helmet, pants, boots; helmet hits and helmets knocked off; pieces drawn on bodies
    fprintf(o, "\"gore\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.0f,%d],", gore::bursts, gore::meatThrown, gore::cogsThrown, gore::sparksThrown, headsOff, ualb::glassTris, ualb::stats.glassBodies, ualb::stats.hearts, ualb::stats.kneels, ualb::stats.headless, ualb::stats.bpm, (int)gibs.size());   // 5.6.0 bursts, meat and cogs thrown, sparks, heads blown off; the glass chest's triangles, bodies drawn through it this frame, hearts drawn, frames knelt or fallen headless, headless frames, the last heart's pace, gibs about
    fprintf(o, "\"ualBody\":[%d,%d,%d,%d,%.3f,%d,%d,%d,%d,%d,%d,%d],", ualb::stats.drawn, ualb::stats.posed, ualb::stats.bad, ualb::stats.lastClip, ualb::stats.handErr, ualb::stats.gpu, ualb::halfTris[0], ualb::halfTris[1], ualb::stats.backs, ualb::stats.lastDir, ualb::stats.carried, ualb::stats.rtBodies);   // (3.9.2 drawn on the graphics card, its halves' triangles, poses backing away)   // 3.9.0 the animated body: drawn, posed, bad vertices, the main clip last posed, how far the right hand fell short of the gun
    fprintf(o, "\"cactus\":[%d,%d,%.0f,%d,%d,%d,%d,%d,%d],", cactus::st, cactus::downed, cactus::hp, cactus::volleys, cactus::slams, cactus::spinesHit, cactus::shotsTaken, cactus::blastsTaken, cactus::rams);
    fprintf(o, "\"cactusAt\":[%.1f,%.1f,%.1f],", cactus::at.x, cactus::at.y, cactus::at.z);
    { fprintf(o, "\"objKinds\":["); for (size_t i = 0; i < obj::list.size(); i++) fprintf(o, "%s%d", i ? "," : "", (int)obj::list[i].k); fprintf(o, "],"); }
    { fprintf(o, "\"objHave\":["); for (size_t i = 0; i < obj::list.size(); i++) fprintf(o, "%s%.2f", i ? "," : "", obj::have(obj::list[i])); fprintf(o, "],"); }
    fprintf(o, "\"objOpen\":%d,", (int)obj::allDone());
    fprintf(o, "\"lesson\":[%d,%d,%d,%d,%.2f],", (int)lessonOn, lesson::step_, lesson::doneN, lesson::skips, lesson::amount);   // 6.1 on, the step, steps done, steps skipped, how far through this one
    fprintf(o, "\"towers\":[%d,%.2f,%.2f,%.2f,%.3f,%.3f,%.0f,%.1f,%.1f],", (int)(W.walkUps.size() / 8), W.walkUps.empty() ? 0.0f : W.walkUps[0], W.walkUps.empty() ? 0.0f : W.walkUps[2], W.walkUps.empty() ? 0.0f : W.walkUps[1], W.walkUps.empty() ? 0.0f : W.walkUps[3], W.walkUps.empty() ? 0.0f : W.walkUps[4], W.walkUps.empty() ? 0.0f : W.walkUps[7], W.walkUps.empty() ? 0.0f : W.walkUps[5], W.walkUps.empty() ? 0.0f : W.walkUps[6]);   // 6.1 how many; the first: its door x y z, the way in, storeys, half width, depth
    { int st = 0; for (size_t i = 0; i + 7 < W.walkUps.size(); i += 8) st += (int)W.walkUps[i + 7]; fprintf(o, "\"towerFloors\":%d,", st); }   // 6.1 the storeys of every tower
    fprintf(o, "\"camShake\":[%.1f,%.1f,%d],", camJerkN ? camJerkSum / camJerkN * 1000 : 0.0f, camJerkMax * 1000, camJerkN);   // 6.1 (FCF_CAMTEST) the on-foot camera's jumps, mm a frame: the mean, the worst; frames
    fprintf(o, "\"meds\":[%d,%d,%d],\"jolt\":[%.3f,%.3f],\"look\":[%.2f,%.2f,%.2f,%.2f,%.2f,%.2f],", me.meds, medsKept, medsUsed, quakeK, dazeK, kit::lookYaw, kit::lookPitch, kit::irDir.x, kit::irDir.y, kit::irDir.z, kit::irApex.y - me.pos.y);   // 6.2.2 (and how high it starts) medkits carried, kept, used; the camera's rumble and daze; the head after the mouse, the goggles' way
    fprintf(o, "\"rainDrops\":%d,", rainDrops); fprintf(o, "\"laser\":[%d,%d,%d,%d,%d,%.2f],", lz::fired, lz::lit, lz::booms, lz::slows, lz::cuts, lz::scaleNow);   // 6.2 beams, chests lit, bodies blown, slow ones, times the camera went, time's speed

    fprintf(o, "\"lift\":[%d,%d,%.2f,%d],", (int)interior::lifts.size(), interior::liftRides, interior::lifts.empty() ? 0.0f : interior::lifts[0].y, interior::lifts.empty() ? 0 : interior::lifts[0].stop);   // 6.1 lifts; stops reached with someone in; the first: its height, its stop
    fprintf(o, "\"glass\":[%d,%d,%d,%d,%d,%d,%d,%d],", (int)panes::all.size(), (int)panes::order.size(), panes::byShot, panes::byBlast, panes::byBody, panes::shardN, panes::sounds, panes::order.empty() ? 0 : solidAt(panes::all[panes::order[0]].c, false));   // 6.2 the towers' panes, those broken; by shots, blasts, bodies; shards thrown, sounds; is the first broken one solid still
    fprintf(o, "\"glassStream\":[%d,%d,%d,%d,%d,%d,%d],", glassTest[0], glassTest[1], glassTest[2], glassTest[3], glassTest[4], glassTest[5], glassTest[6]);   // 6.2 (FCF_GLASSTEST) your tower's panes, the glass quads drawn for them; whole panes drawn after one broke; was it dropped, far off; whole ones when it came back; quads of jagged bits; its holes from afar
    if (interior::lifts.empty()) fprintf(o, "\"liftNear\":[],"); else { int b = 0; for (int i = 1; i < (int)interior::lifts.size(); i++) if (flatDist(interior::lifts[i].c, me.pos) < flatDist(interior::lifts[b].c, me.pos)) b = i; const interior::Lift& l = interior::lifts[b];
      fprintf(o, "\"liftNear\":[%.2f,%d,%d,%.2f,%d,%d,%d,%u,%u,%d,%d,%d],", l.y - l.at[0], l.stop, (int)l.moving, l.door, (int)(interior::myLift == b), (int)(interior::callLift == b), interior::mySel, l.calls, l.goes, interior::pressed, interior::liftChimes, (int)l.at.size()); }   // 6.2 the lift nearest you: its height, its stop, moving, how far open; you in it, at its button, the floor chosen; the floors asked for (from outside, from inside), of all: buttons pressed, chimes; its floors
    if (!interior::lifts.empty()) { int b = 0; for (int i = 1; i < (int)interior::lifts.size(); i++) if (flatDist(interior::lifts[i].c, me.pos) < flatDist(interior::lifts[b].c, me.pos)) b = i; fprintf(o, "\"liftStops\":["); for (size_t i = 0; i < interior::lifts[b].stops.size(); i++) fprintf(o, "%s%d", i ? "," : "", interior::lifts[b].stops[i]); fprintf(o, "],"); }   // 6.2 and the floors it stopped at, in order
    fprintf(o, "\"titleAt\":[%d,%d,%d],", titlePage, titleSel, lesson::row);   // 6.1 the front menu: its page, what is chosen, HOW TO PLAY's row
    fprintf(o, "\"scattered\":[%d,%d,%d],", World::scattered[0].load(), World::scattered[1].load(), World::scattered[2].load());
    fprintf(o, "\"styled\":[%d,%d,%d,%d,%d],", World::styledN[1].load(), World::styledN[2].load(), World::styledN[3].load(), World::styledN[4].load(), World::styledN[5].load());
    fprintf(o, "\"portal\":[%d,%.1f,%.1f,%.1f,%.2f,%d],", (int)portal::have, portal::P.x, portal::P.y, portal::P.z, portal::yaw, portal::used);
    fprintf(o, "\"mmSkiAt\":[%.1f,%.1f],", jet::mine.pos.x, jet::mine.pos.z);
    { Car pc = player; pc.type = player.type; fprintf(o, "\"mmParkGap\":%.3f,", marine::parkCar(pc) ? marine::parkGap(pc) : -1.0f); }
    fprintf(o, "\"mmMenuGap\":%.3f,", marine::parkGap(player));
    fprintf(o, "\"carX\":%.1f,", player.pos.x);
    fprintf(o, "\"carY\":%.1f,", player.pos.y);
    fprintf(o, "\"carZ\":%.1f,", player.pos.z);
    fprintf(o, "\"mmDry\":%d,", [] { int n = 0; if (W.def && W.def->water) for (int i = 0; i < W.n; i += 4) for (int s = -1; s <= 1; s++) { const TS& t = W.ts[i]; float x = t.x + t.tz * ROADW * s, z = t.z - t.tx * ROADW * s; n += W.HW(x, z) > -1.0f; } return n; }());   // (a water track: points of its line, and its edges, less than a metre deep)
    { int a, l, c, w; float m, t; marine::aiTotals(a, l, c, w, m, t);
      fprintf(o, "\"mmAi\":[%d,%d,%d,%d,%.2f,%.1f],", a, l, c, w, m, t); }   // (the computer riders together: airs, landings, clean, wipeouts, most air s, top m/s)
    fprintf(o, "\"mmAiTrails\":%d,", [] { int n = 0; for (int t = 1; t <= NAI; t++) n += wake::trails[t].made > 0; return n; }());
    fprintf(o, "\"jskiWakeFelt\":%.3f,", jet::wakeFelt);
    fprintf(o, "\"craftMade\":%d,", craft::made);
    fprintf(o, "\"craftRefused\":%d,", craft::refused);
    fprintf(o, "\"craftPieces\":%d,", (int)craft::pieces.size());
    fprintf(o, "\"flowersEver\":%d,", roamFlowersEver);
    fprintf(o, "\"cacheRamHits\":%d,", (int)tcache::ramHits);
    fprintf(o, "\"cacheRamMB\":%.1f,", tcache::ramBytes / 1048576.0);
    fprintf(o, "\"floatT\":%.2f,", tm.floatSecs);
    fprintf(o, "\"eyesGrowls\":%d,", eyes::growls);
    fprintf(o, "\"eyesMarks\":%d,", eyes::marks);
    fprintf(o, "\"eyesBlinded\":%d,", eyes::blinded);
    fprintf(o, "\"eyesSent\":%d,", eyes::sent);
    fprintf(o, "\"eyesStareMax\":%.2f,", eyes::stareMax);
    fprintf(o, "\"elemBodyVerts\":%d,", (sandel::buildBody(), (int)sandel::body.bind.size()));
    fprintf(o, "\"elemWaded\":%.1f,", sandel::waded);
    fprintf(o, "\"elemSt\":%d,", sandel::st);
    fprintf(o, "\"elemRises\":%d,", sandel::rises);
    fprintf(o, "\"elemPunches\":%d,", sandel::punches);
    fprintf(o, "\"elemThrows\":%d,", sandel::throws);
    fprintf(o, "\"elemHits\":%d,", sandel::hits);
    fprintf(o, "\"elemDowned\":%d,", sandel::downed);
    fprintf(o, "\"elemHp\":%.0f,", sandel::hp);
    fprintf(o, "\"elemAt\":[%.1f,%.1f,%.1f],", sandel::at.x, sandel::at.y, sandel::at.z);
    fprintf(o, "\"icy\":%d,", (int)W.icy());
    fprintf(o, "\"bearsMade\":%d,", polar::made);
    fprintf(o, "\"bearsNow\":%d,", (int)polar::bears.size());
    fprintf(o, "\"bear0\":[%.1f,%.1f,%.1f],", polar::bears.empty() ? 0.0f : polar::bears[0].p.x, polar::bears.empty() ? 0.0f : polar::bears[0].p.y, polar::bears.empty() ? 0.0f : polar::bears[0].p.z);
    fprintf(o, "\"cubesThrown\":%d,", polar::thrown);
    fprintf(o, "\"cubeHits\":%d,", polar::hits);
    fprintf(o, "\"cubeShieldSaves\":%d,", polar::shieldSaves);
    fprintf(o, "\"bearsDowned\":%d,", polar::downed);
    fprintf(o, "\"bearsRunOver\":%d,", polar::runOver);
    fprintf(o, "\"swell\":%.3f,", swellNow());
    fprintf(o, "\"waves\":%.2f,", trackWaves());
    fprintf(o, "\"seaFar\":%.3f,", std::max(W.seaAmp(1500, 0), W.seaAmp(0, 1500)));
    fprintf(o, "\"seaShore\":%.3f,", seaNearShore());
    fprintf(o, "\"jetRunOver\":%d,", jetdrop::runOver);
    fprintf(o, "\"jetRunOverAI\":%d,", jetdrop::runOverAI);
    fprintf(o, "\"aiAtMinis\":%d,", tm.aiAtMinis);
    fprintf(o, "\"aiAtWardens\":%d,", tm.aiAtWardens);
    fprintf(o, "\"aiShieldsUp\":%d,", tm.aiShieldsUp);
    fprintf(o, "\"aiMiniKills\":%d,", tm.aiMiniKills);
    fprintf(o, "\"wardenShots\":%d,", director::randShots);
    fprintf(o, "\"wardenFells\":%d,", director::randFells);
    fprintf(o, "\"rocketWrecks\":%d,", tm.rocketWrecks);
    fprintf(o, "\"rocketDmg\":%d,", tm.rocketDmg);
    fprintf(o, "\"carHpNow\":%.0f,", player.hp);
    fprintf(o, "\"rocketLock\":%d,", lockTgt);
    fprintf(o, "\"wrecksLeft\":%d,", (int)wrecks.size());
    fprintf(o, "\"wrecksMade\":%d,", wrecksMade);
    fprintf(o, "\"mp3\":\"%s\",", mp3::playing.c_str());
    fprintf(o, "\"mp3Want\":\"%s\",", mp3::wanted.c_str());
    fprintf(o, "\"radio\":\"%s\",", radio::status.c_str());
    fprintf(o, "\"radioUrl\":\"%s\",", radioUrlNow().c_str());
    fprintf(o, "\"feetPlant\":[%d,%d,%d],", feetN, ualb::feetLifted, ualb::feetDrops);
    fprintf(o, "\"melee\":[%d,%d,%d],", meleeThrown, (int)me.punchN, me.gun);
    fprintf(o, "\"roofRooms\":[%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f],", (int)(W.roofRooms.size() / 5), br::roofStash, W.roofRooms.size() >= 5 ? W.roofRooms[0] : 0.0f, W.roofRooms.size() >= 5 ? W.roofRooms[1] : 0.0f, W.roofRooms.size() >= 5 ? W.roofRooms[2] : 0.0f, W.roofRooms.size() >= 5 ? W.roofRooms[3] : 0.0f, W.roofRooms.size() >= 5 ? W.roofRooms[4] : 0.0f);   // (5.2.1 tests: rooms on roofs, stashes laid in them, the first room x y z and its door's way out)   // (5.2.1 tests: quick punches thrown, your punches, the gun in hand)   // (5.1.10 tests: frames looked at, feet lifted onto the floor, bodies dropped over 3 cm)
    fprintf(o, "\"wreckX\":%.1f,", wrecks.empty() ? 0.0f : wrecks.back().pos.x);
    fprintf(o, "\"wreckY\":%.1f,", wrecks.empty() ? 0.0f : wrecks.back().pos.y);
    fprintf(o, "\"wreckZ\":%.1f,", wrecks.empty() ? 0.0f : wrecks.back().pos.z);
    fprintf(o, "\"debris\":%d,", (int)debris.size());
    fprintf(o, "\"roadDist\":%.1f,", W.RD(player.pos.x, player.pos.z));
    fprintf(o, "\"maxDeck\":%.2f,", tm.maxDeck);
    fprintf(o, "\"maxGap\":%.3f,", tm.maxGap);
    fprintf(o, "\"intro\":%.2f,", introT);
    fprintf(o, "\"gridDrift\":%.3f,", tm.gridDrift);
    fprintf(o, "\"countdown\":%.2f,", std::max(countdown, 0.0f));
    fprintf(o, "\"offroadT\":%.1f,", tm.offroadT);
    fprintf(o, "\"bridges\":%d,", (int)W.cross.size());
    fprintf(o, "\"dist\":%.1f,", tm.dist);
    fprintf(o, "\"heading\":%.3f,", tm.heading);
    fprintf(o, "\"simT\":%.2f,", tm.simT);
    fprintf(o, "\"bright\":%d,", vidBright);
    fprintf(o, "\"rt\":%d,", rt::active() ? rt::preset() : 0);   // 3.6.10.73 the ray-tracing preset in use
    fprintf(o, "\"rtAvail\":%d,", (int)rt::available());
    fprintf(o, "\"rtMs\":%.3f,", rt::gpuMs());
#ifdef FCF_GFX_VK
    fprintf(o, "\"vkGpuMs\":%.3f,\"vkTs\":%d,", gfx::vk::gpuFrameMs, gfx::vk::tsPool ? 1 : 0);   // (5.1.3 the whole frame on the GPU, F3)
    fprintf(o, "\"vkAsync\":[%d,%d],", vkp::d.async, gfx::vk::asyncFrames);   // (5.2.0 the ray tracing's queue: 0 the graphics queue, 1 a compute queue of its own, 2 forced split on one; split frames submitted)
#endif
    fprintf(o, "\"rtFrames\":%d,\"rtResets\":%d,", rtFrames, rt::resets());   // (3.9.7 rtResets: frames whose denoised history was thrown away)
#ifndef FCF_GFX_XSDK
    fprintf(o, "\"q2\":[%d,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f],", (int)q2::loaded, q2::faces, q2::tris, q2::texs, q2::entered, q2::left, (int)q2::inside, q2::start.x, q2::start.y, q2::start.z);
    { int awake = 0, aliveN = 0; for (const auto& t : q2mon::th) if (t.kind == q2mon::K_MON && t.st != q2mon::S_DEAD) { aliveN++; if (t.st != q2mon::S_IDLE) awake++; }
      fprintf(o, "\"q2mon\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d],", q2mon::monsters, aliveN, awake, q2mon::kills, q2mon::items, q2mon::taken, q2mon::barrels, q2mon::shotsAt, q2mon::hitsOn, q2mon::modelsRead, q2mon::skinsRead, q2mon::drawnTris, q2mon::respawns); }   // (4.6 monsters, alive, after you, killed; items, taken; barrels; shots at you, hits; models and skins read; triangles drawn; 4.6.1 times back at its start)
    fprintf(o, "\"q2parts\":[%d,%d,%d,%d,%d,%d],", (int)q2::movers.size(), q2::opened, q2::pressed, (int)q2::waters.size(), (int)me.swim, q2::beaconN);   // (3.9.10 its moving parts, doors opened, buttons pressed, water volumes; you swimming)   // (3.9.9 the Quake 2 level: loaded, faces, triangles, textures, times in, times out, inside now, its start)
#endif
    { const phys::Body* s0 = nullptr; const phys::Body* s1 = nullptr; int mv = 0; for (const auto& b : phys::bodies) if (b.in) { if (!s0) s0 = &b; if (!s1 && fabsf(b.home.y - s0->home.y) > 0.5f && flatDist(b.home, s0->home) < 0.1f) s1 = &b; mv += len(b.p - b.home) > 0.3f; }
      fprintf(o, "\"towerStock\":[%d,%d,%.2f,%.2f,%.2f,%.2f],", phys::upstairs(), mv, s0 ? s0->home.x : 0.0f, s0 ? s0->home.y : 0.0f, s0 ? s0->home.z : 0.0f, s1 ? s1->p.y - s1->home.y : 0.0f); }   // 6.1 the crates and drums up the towers: how many, how many moved; the first's place; how far the one on it has come down
    { const phys::Body* b0 = phys::bodies.empty() ? nullptr : &phys::bodies[0]; fprintf(o, "\"phys\":[%d,%d,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f],", (int)phys::bodies.size(), phys::awakeN, phys::moved(), phys::toppled(), phys::carHits, phys::kicks, phys::blasts, phys::shots,
        b0 ? b0->p.x : 0.0f, b0 ? b0->p.y : 0.0f, b0 ? b0->p.z : 0.0f, b0 ? flatDist(b0->p, b0->home) : 0.0f); }   // (3.9.13 physics objects: how many, awake, moved, toppled, car hits, shoves, blasts, shots; the first's place and how far it went)
    if (colProbeOn) { colProbe(); fprintf(o, "\"colProbe\":[%d,%d,%d,%d],", colProbeRes[0], colProbeRes[1], colProbeRes[2], colProbeRes[3]); }   // (3.9.12)
    fprintf(o, "\"interiors\":[%d,%d,%d,%d,%d],", interior::loaded, interior::failed, interior::layers, interior::tris, g_interiorShops); fprintf(o, "\"indoorZones\":%d,", (int)(W.zones.size() / 11)); fprintf(o, "\"interiorPlay\":[%d,%d,%d,%d,%d],", (int)interior::doors.size(), interior::opened, (int)interior::switches.size(), interior::toggles, (int)(W.iprops.size() / 5));   // (4.1 doors, opened, switches, toggled, stock)
    if (W.idoors.size() >= 11) fprintf(o, "\"interiorDoor\":[%.2f,%.2f,%.2f,%.3f,%.3f,%.2f],", W.idoors[0], W.idoors[1], W.idoors[2], W.idoors[3], W.idoors[4], W.idoors[5]);   // (4.1 tests: the first door: its hinge, along, width)
    if (W.iswitches.size() >= 5) fprintf(o, "\"interiorSwitch\":[%.2f,%.2f,%.2f,%.3f,%.3f],", W.iswitches[0], W.iswitches[1], W.iswitches[2], W.iswitches[3], W.iswitches[4]); fprintf(o, "\"interiorAt\":[%.2f,%.2f,%.2f,%.2f,%.2f],", g_interiorAt[0], g_interiorAt[1], g_interiorAt[2], g_interiorAt[3], g_interiorAt[4]);   // (4.0 interiors: read, failed, texture layers, triangles; shops fitted with one)
    fprintf(o, "\"colTris\":[%d,%.2f,%.2f,%.2f,%.2f],", (int)W.ctris.size(), W.ctRock[0], W.ctRock[1], W.ctRock[2], W.ctRock[3]);   // (3.9.8 the triangle collider: its triangles; a lone rock to jump onto: x z, its top, the ground)
    fprintf(o, "\"rtLights\":%d,", rtLightsN);   // 3.7 the lights traced this frame
    fprintf(o, "\"rtFeat\":%d,", rt::features());
    fprintf(o, "\"rtFog\":%d,", (int)rtFogOn);   // 3.7.2 the fog took its light from the trace
    fprintf(o, "\"rtRefr\":%d,", (int)rtRefrOn);   // 3.7.1 the sea drew the traced refraction
    fprintf(o, "\"aa\":%d,", vidAA);
    fprintf(o, "\"af\":%d,", vidAF);
    fprintf(o, "\"full\":%d,", (int)vidFull);
    fprintf(o, "\"resW\":%d,", vidW);
    fprintf(o, "\"resH\":%d,", vidH);
    fprintf(o, "\"vsync\":%d,", (int)vidVsync);
    fprintf(o, "\"renderW\":%d,", lastRW);
    fprintf(o, "\"renderH\":%d,", lastRH);
    fprintf(o, "\"maxAF\":%d,", maxAF);
    fprintf(o, "\"optPage\":%d,", optPage);
    fprintf(o, "\"binds\":\"%s\",", bindStr.c_str());
    fprintf(o, "\"servers\":\"%s\",", srvStr.c_str());
    fprintf(o, "\"touch\":%d,", (int)touchOn);
    fprintf(o, "\"touchBtns\":\"%s\",", tbStr.c_str());
    fprintf(o, "\"hdr\":%d,", (int)hdrOK);
    fprintf(o, "\"deskW\":%d,", deskW > 100000 ? 0 : deskW);
    fprintf(o, "\"deskH\":%d,", deskH > 100000 ? 0 : deskH);
    fprintf(o, "\"net\":%d,", (int)nc.connected);
    fprintf(o, "\"netId\":%d,", nc.id);
    fprintf(o, "\"netPhase\":%d,", (int)nc.phase);
    fprintf(o, "\"netPlayers\":%d,", (int)nc.count);
    fprintf(o, "\"netMaxPlayers\":%d,", nc.maxCount);
    fprintf(o, "\"netPlace\":%d,", (int)nc.myPlace);
    fprintf(o, "\"netPlaceFull\":%d,", (int)nc.placeFull);
    fprintf(o, "\"netRace\":%d,", (int)netRace);
    fprintf(o, "\"netRemoteMoved\":%.1f,", remoteMoved);
    lan::json(o);   // 6.3
    deep::json(o);   // 6.5
    fprintf(o, "\"walkMe\":[%d,%d,%d,%d,%d,%d],", walkMe[0], walkMe[1], walkMe[2], walkMe[3], walkMe[4], walkMe[5]); fprintf(o, "\"walkAudit\":["); for (int k = 0; k < 10; k++) fprintf(o, "%s%d", k ? "," : "", walkAudit[k]); fprintf(o, "],"); { int fx = 0, want = (int)interior::doors.size(); for (const auto& d : W.ctDyn) fx += d.fixed; for (const auto& l : interior::lifts) want += 1 + (int)l.gate.size(); fprintf(o, "\"doorSolids\":[%d,%d],", fx, want); }   // 6.4 (doors and lifts solid; what there should be: the same)
    fprintf(o, "\"netError\":\"%s\",", nc.error);
    fprintf(o, "\"champOn\":%d,", (int)champOn);
    fprintf(o, "\"champRound\":%d,", champRound);
    fprintf(o, "\"champDone\":%d,", (int)champDone);
    fprintf(o, "\"champTotal\":%d,", champTotal());
    fprintf(o, "\"champYou\":%d,", champPts[0]);
    fprintf(o, "\"shdSiteX\":%.1f,", shdSite.x);
    fprintf(o, "\"shdSiteZ\":%.1f,", shdSite.z);
    fprintf(o, "\"shdPath\":%d,", (int)shdPath.size());
    fprintf(o, "\"seeded\":%d}\n", (int)grngSeeded);
}
static void printDump(FILE* o) {
    fprintf(o, "{\"track\":%d,\"weather\":%d,\"name\":\"%s\",\"trackLen\":%d,\"start\":[%.1f,%.1f,%.1f],\"checkpoints\":[", W.id, weather, W.def->name, W.n, W.ts[0].x, W.ts[0].y, W.ts[0].z);
    for (int c = 0; c < NCP; c++) { const TS& s = W.ts[c * W.n / NCP]; fprintf(o, "%s[%.1f,%.1f,%.1f]", c ? "," : "", s.x, s.y, s.z); }
    fprintf(o, "],\"keys\":[");
    for (size_t k = 0; k < W.keys.size(); k++)
        fprintf(o,
                "%s{\"kind\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"ground\":%.1f,\"startX\":%.1f,\"startZ\":%.1f,\"startYaw\":%.3f,\"startGround\":%.1f,\"seconds\":%.0f}",
                k ? "," : "", W.recipes[k].kind, W.keys[k].x, W.keys[k].y, W.keys[k].z, W.H(W.keys[k].x, W.keys[k].z), W.recipes[k].x, W.recipes[k].z,
                W.recipes[k].yaw, W.H(W.recipes[k].x, W.recipes[k].z), W.recipes[k].secs);
    fprintf(o, "],\"crs\":["); for (size_t c = 0; c < W.crs.size(); c++) { fprintf(o, "%s[%d", c ? "," : "", W.crs[c].kind); for (size_t i = 0; i < W.crs[c].ts.size(); i += 4) fprintf(o, ",%.1f,%.1f,%.1f", W.crs[c].ts[i].x, W.crs[c].ts[i].z, W.crs[c].ts[i].y); fprintf(o, "]"); }   // (5.0 the other courses: kind, then x z y every 4 m)
    { int hitB = 0, hitR = 0; float bump = 0;   // (5.0 what is in a course's way: boxes standing on it, ramps on the gravel one, the biggest step between the ribbon and the ground under it)
      for (const World::Course& k : W.crs) for (size_t i = 0; i < k.ts.size(); i += 2) { const TS& t = k.ts[i];
          for (int sgn = -1; sgn <= 1; sgn++) { float x = t.x + t.tz * sgn * ROADW * 0.8f, z = t.z - t.tx * sgn * ROADW * 0.8f;
              for (int bi : W.cell(x, z)) { const Box& b = W.boxes[bi]; if (b.top < t.y + 0.4f || b.y0 > t.y + 3) continue; float dx = x - b.cx, dz = z - b.cz, lx = dx * b.ca - dz * b.sa, lz = dx * b.sa + dz * b.ca; if (fabsf(lx) < b.hx && fabsf(lz) < b.hz) { hitB++; if (getenv("FCF_TRACE")) fprintf(stderr, "box at %.0f %.0f size %.1f %.1f top %.1f (ribbon %.1f)\n", b.cx, b.cz, b.hx, b.hz, b.top, t.y); break; } }
              if (W.RD(x, z) > ROADW + 1.5f && fabsf(W.H(x, z) - t.y) > bump) { bump = fabsf(W.H(x, z) - t.y); if (getenv("FCF_TRACE")) fprintf(stderr, "step %.2f at %.0f %.0f (ribbon %.1f ground %.1f rd %.1f)\n", bump, x, z, t.y, W.H(x, z), W.RD(x, z)); } }
          if (k.kind == 1) for (const Ramp& r : W.ramps) if (!r.sea && r.thick > 1e8f && hypotf(r.x - t.x, r.z - t.z) < ROADW + 4) hitR++; }
      fprintf(o, "],\"crsHit\":[%d,%d,%.2f", hitB, hitR, bump); }
    fprintf(o, "],\"ramps\":["); for (size_t k = 0; k < W.ramps.size(); k++) { const Ramp& r = W.ramps[k]; fprintf(o, "%s{\"x\":%.1f,\"z\":%.1f,\"heading\":%.3f,\"base\":%.1f,\"rise\":%.1f,\"len\":%.1f}", k ? "," : "", r.x, r.z, atan2f(r.sa, r.ca), r.base, r.rise, r.len); }
    fprintf(o, "],\"bridges\":["); for (size_t k = 0; k < W.cross.size(); k++) { const TS& b = W.ts[W.cross[k]]; fprintf(o, "%s{\"x\":%.1f,\"z\":%.1f,\"deck\":%.2f,\"under\":%.2f}", k ? "," : "", b.x, b.z, b.y, W.H(b.x, b.z)); }
    fprintf(o, "],\"loop\":["); for (int i = 0; i < W.n; i += 4) fprintf(o, "%s[%.1f,%.1f,%.1f,%.1f,%d]", i ? "," : "", W.ts[i].x, W.ts[i].y, W.ts[i].z, W.baseHeight(W.ts[i].x, W.ts[i].z), (int)W.ts[i].tun);
    fprintf(o, "],\"tunnel\":[%d,%d,%d,%d],\"heights\":[", W.tunA, W.tunB, W.glassA, W.glassB); for (int j = 0; j < 96; j++) for (int i = 0; i < 96; i++) fprintf(o, "%s%.1f", i || j ? "," : "", W.H(-HALF + (i + 0.5f) * 16, -HALF + (j + 0.5f) * 16));
    fprintf(o, "],\"shortcuts\":["); for (size_t k = 0; k < W.brs.size(); k++) { const World::Branch& br = W.brs[k]; int blocked = 0;
        for (const TS& b : br.ts) for (auto& bx : W.boxes) { float dx = b.x - bx.cx, dz = b.z - bx.cz, r = BRANCH_W + std::max(bx.hx, bx.hz); if (dx * dx + dz * dz < r * r) { blocked++; break; } }
        fprintf(o, "%s{\"a\":%d,\"b\":%d,\"len\":%.1f,\"blocked\":%d,\"pts\":[", k ? "," : "", br.a, br.b, br.len, blocked);
        for (size_t i = 0; i < br.ts.size(); i += 4) fprintf(o, "%s[%.1f,%.1f,%.1f]", i ? "," : "", br.ts[i].x, br.ts[i].y, br.ts[i].z); fprintf(o, "]}"); }
    fprintf(o, "],\"crates\":["); for (size_t k = 0; k < crates.size(); k++) fprintf(o, "%s{\"x\":%.1f,\"z\":%.1f}", k ? "," : "", crates[k].p.x, crates[k].p.z);
    fprintf(o, "],\"onStreet\":["); { int cnt = 0;   // buildings (not street furniture) whose footprint reaches past the kerb of a backstreet: should be none
        for (auto& b : W.boxes) { if ((b.hx < 1.5f && b.hz < 1.5f) || b.y0 > W.H(b.cx, b.cz) + 3) continue; bool hit = false;   // (3.9.4 nor a rooftop boardwalk high over one)
            for (float u = -1; u <= 1.001f && !hit; u += 0.1f) for (float v = -1; v <= 1.001f; v += 0.1f) { float lx = u * b.hx, lz = v * b.hz, x = b.cx + b.ca * lx + b.sa * lz, z = b.cz - b.sa * lx + b.ca * lz;
                float rd = W.RD(x, z); if (W.cityGround(x, z) && !W.inKeyLot(x, z) && ((rd > World::LANE1 && std::min(World::alleyDist(x), World::alleyDist(z)) < 3.9f) || (rd > World::FRONT0 && rd <= World::LANE1 && std::min(World::alleyDist(x), World::alleyDist(z)) < 3.9f && World::sideStreet(x, z)) || fabsf(rd - 0.5f * (World::LANE0 + World::LANE1)) < 2.9f)) { hit = true; break; } }   // (3.6.10.70 the backstreets start behind the service lane; nothing on the lane)
            if (hit) fprintf(o, "%s[%.0f,%.0f,%.1f,%.1f]", cnt++ ? "," : "", b.cx, b.cz, b.hx, b.hz); } }
    fprintf(o, "],\"keyStreet\":["); for (size_t k = 0; k < W.keyStreet.size(); k++) fprintf(o, "%s%.1f", k ? "," : "", W.keyStreet[k]);
    fprintf(o, "],\"boxes\":%d}\n", (int)W.boxes.size());
}
// every key press comes through here: the window's events and --press (tests)
// an added car's unlock code, typed on the main menu (model.h carOpen; the codes in cars_extra.h)
static std::string codeTyped;
static bool typeCode(SDL_Keycode k) {   // true: the key was part of a code (two letters of one in a row, on), not a menu key
    if (!((k >= 'a' && k <= 'z') || (k >= '0' && k <= '9'))) { codeTyped.clear(); return false; }
    codeTyped += (char)toupper((int)k); if (codeTyped.size() > 16) codeTyped.erase(0, codeTyped.size() - 16);
    for (int t = NBASECARS; t < NALLCARS; t++) { const char* c = EXTRA_CODES[t - NBASECARS]; size_t n = strlen(c);
        if (!n || carOpen(t) || codeTyped.size() < n || codeTyped.compare(codeTyped.size() - n, n, c)) continue;
        carUnlocked += std::string(c) + " "; codeTyped.clear(); saveCfg(); selCar = t;
        snprintf(codeMsg, sizeof codeMsg, "%s UNLOCKED", SPECS[t].name); codeT = T; tone(660, 0.12f, 0.5f, 2); tone(990, 0.25f, 0.5f, 2); return true; }
    for (int t = NBASECARS; t < NALLCARS; t++) { const char* c = EXTRA_CODES[t - NBASECARS]; size_t n = strlen(c);   // part way through one
        for (size_t m = std::min(n - (n > 0), codeTyped.size()); m >= 2; m--) if (!codeTyped.compare(codeTyped.size() - m, m, c, m)) return true; }
    return false;
}
static void handleKey(SDL_Keycode k, int sc) {
    if (cheat::key(k)) return;   // (6.6)
    if (k == SDLK_AC_BACK) k = SDLK_ESCAPE;   // Android's back button
    if (state == TITLE && typeCode(k)) return;
    if (k == SDLK_F11) { vidFull = !vidFull; applyVideo(); saveCfg(); return; }
    if (k == SDLK_F12) { capWant = true; return; }   // (3.7.6 a capture)
    if (k == SDLK_F3) { perfOn = !perfOn; return; }   // (5.0.2 the frame timer: hud.h drawPerf)
    if (state == OPTS && optCapture) {   // waiting for the key to bind; Esc backs out
        if (k != SDLK_ESCAPE && k != SDLK_F1 && sc > 0) { setBind(optRow, optCol, sc); saveCfg(); tone(520, 0.12f, 0.4f, 2); } optCapture = false; return;
    }
    if (k == SDLK_F1 && (state == TITLE || (state == PAUSED && !netRace))) { optReturn = state; state = OPTS; findSongs(); optRow = 0; optCapture = false; tone(700, 0.08f, 0.3f, 2); return; }
    if (state != RACE && state != NETJOIN && state != EVEDIT) { if (k == SDLK_a) k = SDLK_LEFT;   // (menus take WASD as arrows; the event editor wants its letters: CTRL+S, flying)
        if (k == SDLK_d) k = SDLK_RIGHT; if (k == SDLK_w && state != EDIT) k = SDLK_UP; if (k == SDLK_s) k = SDLK_DOWN; }   // (3.6.10.67 not W in the track editor: W makes a water race there, the user found it only panned)
    onKey(k, sc);
}
// fingers (and, with --touch, the mouse) on the on-screen buttons. x, y in HUD units
static void touchPress(int b) {
    const TouchBtn t = tbtn[b];
    if (t.act == TA_RESET) { if (state == PAUSED) state = RACE; doReset(); } else if (t.act == TA_FIRE) { if (!me.on) fireRocket(); } else if (t.act == TA_ITEM) useItem(); else if (t.act == TA_ITEMSEL) switchItem(); else if (t.act == TA_CAM) camMode = (camMode + 1) % 3;
    else if (t.act == TA_EXIT) { if (!liftUse()) footToggle(); } else if (t.act == TA_RELOAD) reloadMe(); else if (t.act == TA_LIFT) liftUse(); else if (t.act == TA_LIFTUP || t.act == TA_LIFTDN) liftPick(t.act == TA_LIFTUP ? 1 : -1);   // (6.2)
    else if (t.act == TA_AIM) { if (me.on && me.alive) { touchAds = !touchAds; tone(touchAds ? 760 : 520, 0.05f, 0.25f, 2); } } else if (t.act == TA_NADE) throwGrenade();   // (2.9.9.29)
    else if (t.act == TA_GUNSEL) { if (me.on && me.alive && haveGun(me, (int)t.key)) { if ((int)t.key == me.gun) tapGun(); else selectGun(me, (int)t.key); } touchGunMenu = false; touchLaid = -1; tone(900, 0.05f, 0.25f, 2); }   // 2.9.1 a gun picked from the menu   // (TA_WEAPON acts when the finger lifts: touchUp)
    else if (t.key) handleKey(t.key, t.key == SDLK_RETURN ? SDL_SCANCODE_RETURN : 0);
}
static int touchHit(float x, float y) { for (size_t i = 0; i < tbtn.size(); i++) if (x >= tbtn[i].x && x <= tbtn[i].x + tbtn[i].w && y >= tbtn[i].y && y <= tbtn[i].y + tbtn[i].h) return (int)i; return -1; }
static void touchDown(SDL_FingerID id, float x, float y) {
    if (!touchOn) { touchOn = true; touchLaid = -1; touchLayout(); return; }           // the first touch only brings the buttons up
    touchLayout(); int b = touchHit(x, y);
    if (b < 0 && state == RACE && (!me.on || jet::isRiding())) for (size_t i = 0; i < tbtn.size(); i++) if (tbtn[i].hold == B_GAS) {   // 2.9.9.10 a thumb just off GAS's edge is on GAS
        float cx = tbtn[i].x + tbtn[i].w / 2, cy = tbtn[i].y + tbtn[i].h / 2, r = tbtn[i].w / 2 * 1.35f; if ((x - cx) * (x - cx) + (y - cy) * (y - cy) < r * r) b = (int)i; }
    if (b < 0) {
#ifdef FCF_EDITOR
        if (state == EDIT) { edTouchDown(id, x, y); return; }
#endif
        if (touchGunMenu) { touchGunMenu = false; touchLaid = -1; return; }   // (a tap off the weapon menu closes it)
        if ((!me.on || jet::isRiding()) && state == RACE && optTouchSteer == 0 && !tsteer.on && x < uiW * 0.45f && y > 300) { tsteer.on = true; tsteer.id = id; tsteer.ox = tsteer.x = x; tsteer.oy = tsteer.y = y; }   // (3.6.10.65 and on the jetski)   // 2.9.5 the steering stick, where the thumb lands
        else if (me.on && !jet::isRiding() && state == RACE && !tstick.on && x < uiW * 0.5f && y > 150) { tstick.on = true; tstick.id = id; tstick.ox = tstick.x = x; tstick.oy = tstick.y = y; }
        else if (me.on && state == RACE && !taim.on && x >= uiW * 0.5f && y > 110) { taim.on = true; taim.id = id; taim.x = x; taim.y = y; }   // 2.9.1 the crosshair and the trigger
        // lists: tap a row to pick it, tap the picked one again to choose it
        const float mx = x, Wd = uiW;   // (the menus are drawn in the same units)
        if (lan::tap(x, y)) return;   // (6.3)
        if (state == NETJOIN && lan::page == 0 && !nc.on && srvMode == 0 && y >= 145 && y < 145 + 40 * (float)servers.size() && fabsf(mx - Wd / 2) < 580) {
            int r = (int)((y - 145) / 40); if (r == srvSel) handleKey(SDLK_RETURN, SDL_SCANCODE_RETURN); else { srvSel = r; tone(700, 0.08f, 0.3f, 2); } }
        if (state == NETLOBBY && shareOpen) {
            std::vector<int> mine = shareList(); int ns = (int)mine.size(), first = std::max(0, std::min(shareSel - 3, ns - 7)), shown = std::min(ns, 7);
            if (fabsf(mx - Wd / 2) < 300 && y >= 208 && y < 208 + 40 * shown) { int r = first + (int)((y - 208) / 40); if (r == shareSel) handleKey(SDLK_RETURN, SDL_SCANCODE_RETURN); else { shareSel = r; tone(700, 0.08f, 0.3f, 2); } }
        }
        return;
    }
    if (tbtn[b].hold >= 0) fingers.push_back({ id, b }); else { fingers.push_back({ id, b, x }); touchPress(b); }   // (touchPress may change the screen, which clears the fingers)
}
static void touchMove(SDL_FingerID id, float x, float y) {   // sliding a thumb from one held button to its neighbour (left to right) carries the hold across
#ifdef FCF_EDITOR
    if (state == EDIT) { edTouchMove(id, x, y); return; }
#endif
    if (tsteer.on && tsteer.id == id) { float R = touchSteerR(); tsteer.x = x; tsteer.y = y; if (x - tsteer.ox > R) tsteer.ox = x - R; if (tsteer.ox - x > R) tsteer.ox = x + R; return; }   // (past full lock the middle follows, so the way back is short)
    if (tstick.on && tstick.id == id) { tstick.x = x; tstick.y = y; return; }
    if (taim.on && taim.id == id) { if (touchAds && me.on) { float k = 0.0042f * (optAimSens / 100.0f) * (1 - 0.85f * scopeK()); footYaw -= (x - taim.x) * k; footPitch = clampf(footPitch + (y - taim.y) * k, FOOT_PITCH_UP, 0.9f); }   // (2.9.9.29 aiming: the finger turns the view)
        taim.x = x; taim.y = y; return; }
    // 2.9.9.10 a thumb on GAS stays on GAS (it slid onto DRIFT or BRAKE and let go of the throttle: the flaky GAS); from GAS it
    // can still slide onto NITRO, which accelerates too
    for (auto& f : fingers) if (f.id == id && f.btn >= 0 && f.btn < (int)tbtn.size() && tbtn[f.btn].hold >= 0) { int b = touchHit(x, y);
        if (b >= 0 && tbtn[b].hold >= 0 && (tbtn[f.btn].hold != B_GAS || tbtn[b].hold == B_NITRO)) f.btn = b; }
    for (auto& f : fingers) if (f.id == id && f.btn >= 0 && f.btn < (int)tbtn.size() && tbtn[f.btn].act == TA_WEAPON && fabsf(x - f.sx) > 45) { cycleGunDir(x > f.sx ? 1 : -1); f.sx = x; f.swiped = true; }   // 2.7 a swipe across GUN: next / previous, a step per 45
}
static void touchUp(SDL_FingerID id) {
#ifdef FCF_EDITOR
    if (edt.n && edTouchUp(id)) return;
#endif
    if (tstick.on && tstick.id == id) tstick.on = false;
    if (tsteer.on && tsteer.id == id) tsteer.on = false;
    if (taim.on && taim.id == id) taim.on = false;
    for (size_t i = 0; i < fingers.size();) if (fingers[i].id == id) { Finger f = fingers[i]; fingers.erase(fingers.begin() + i); if (f.btn >= 0 && f.btn < (int)tbtn.size() && tbtn[f.btn].act == TA_WEAPON && !f.swiped) { if (jet::isRiding()) jet::holster(); else touchGunMenu = !touchGunMenu; touchLaid = -1; } } else i++; }   // (2.9.1 a tap on GUN opens the weapon menu; a swipe still steps through)
static int touchFind(const std::string& label) { touchLayout(); for (size_t i = 0; i < tbtn.size(); i++) if (label == tbtn[i].label) return (int)i; return -1; }
static std::vector<std::string> touchHoldLabels;   // --touchhold LABEL (tests): a finger that never lets go
struct Press { float t; std::string name; }; static std::vector<Press> presses, taps, holdsAt; static float fixedT = 0;   // --press T:KEY, --tap T:LABEL
static void pressNamed(const std::string& n) {
    static const struct { const char* n; SDL_Keycode k; } special[] = { { "RETURN", SDLK_RETURN }, { "ENTER", SDLK_RETURN }, { "ESCAPE", SDLK_ESCAPE }, { "ESC", SDLK_ESCAPE }, { "TAB", SDLK_TAB }, { "BACKSPACE", SDLK_BACKSPACE }, { "SPACE", SDLK_SPACE }, { "DELETE", SDLK_DELETE } };
    for (auto& sp : special) if (n == sp.n) { handleKey(sp.k, SDL_GetScancodeFromName(n == "ENTER" ? "Return" : n == "ESC" ? "Escape" : n.c_str())); return; }
    int sc = SDL_GetScancodeFromName(n.c_str()); if (!sc) return;
    handleKey(n.size() == 1 ? (SDL_Keycode)tolower((unsigned char)n[0]) : SDL_SCANCODE_TO_KEYCODE(sc), sc);
}
struct HoldAt { float t, dur; int sc; bool on = false; }; static std::vector<HoldAt> holdAts;   // 2.8 --holdat T:KEY[:SECONDS] (tests): a key held down for a while (0.15 s if not said)
static void stepFixed() { float d = 1 / 60.f; fixedT += d;
#ifdef FCF_EDITOR
    if (evx::tape::cliDue()) { evx::tape::seek(evx::tape::cliTo); evx::tape::cliAt = -1; }   // (--tapeback A:B)
#endif
    for (auto& p : presses) if (p.t >= 0 && fixedT >= p.t) { p.t = -1; pressNamed(p.name); }
    for (auto& p : holdsAt) if (p.t >= 0 && fixedT >= p.t) { p.t = -1; int sc = SDL_GetScancodeFromName(p.name.c_str()); if (sc) heldKeys.push_back(sc); }   // (--hold T:KEY)
    for (auto& h : holdAts) { bool want = fixedT >= h.t && fixedT < h.t + h.dur; if (want && !h.on) heldKeys.push_back(h.sc); if (!want && h.on) { auto it = std::find(heldKeys.begin(), heldKeys.end(), h.sc); if (it != heldKeys.end()) heldKeys.erase(it); } h.on = want; }
    for (auto& p : taps) if (p.t >= 0 && fixedT >= p.t) { p.t = -1; int b = touchFind(p.name); if (b >= 0) { touchDown(7000, tbtn[b].x + tbtn[b].w / 2, tbtn[b].y + tbtn[b].h / 2); touchUp(7000); } }
    for (size_t k = 0; k < touchHoldLabels.size(); k++) {
        SDL_FingerID id = 8000 + (SDL_FingerID)k;
        bool have = false;
        for (auto& f : fingers)
            if (f.id == id) have = true;
        int b = touchFind(touchHoldLabels[k]);
        if (!have && b >= 0) fingers.push_back({id, b});
    }
#ifdef FCF_EDITOR
    if (evx::tape::racing()) slowT = 0;   // (fcfedit's preview runs at the tape's speed, as on screen)
#endif
    if (slowT > 0) {
        slowT -= d;
        d *= 0.3f;
    }
    d *= lz::clock(d);
    update(d); stepGlassTest(); stepLiftTest(d);
}

#ifdef FCF_GFX_XSDK
static bool bootColorFrame(uint32_t argb) {
    uint32_t address = 0;
    if (!NT_SUCCESS(xsdk_present_begin(&address, 5000))) return false;
    xsdk_gpu_set_target((uint32_t)display.width, (uint32_t)display.height);
    xsdk_gpu_resolve(address, (uint32_t)display.width, (uint32_t)display.height, argb);
    xsdk_gpu_resolve(address, (uint32_t)display.width, (uint32_t)display.height, argb);
    xsdk_present_end();
    return true;
}
// Start-up colour stages (red ... white, half a second each) and the five black/white seconds after them show how far a
// hanging boot got. They are for debugging only: build with -DFCF_XSDK_BOOT_COLORS to see them.
static void bootColor(uint32_t argb) {
#ifndef FCF_XSDK_BOOT_COLORS
    (void)argb; return;
#endif
    uint64_t until = plat::ticks() + (uint64_t)(plat::tickFreq() * 0.5);
    do { if (!bootColorFrame(argb)) return; } while (plat::ticks() < until);
}
#endif


// --branchscan T (tools): where a shortcut on track T would be worth having. Every stretch [a, b] inside one checkpoint
// stretch, shaped as the game would (World::branchCurve), that is clearly shorter than the loop, keeps well clear of the
// rest of the road, stays out of the water, has no steep grades or tight corners and clears the existing shortcuts
static void branchScan(int t) {
    W.build(t); int n = W.n; 
    struct Cand { float a, b, save, ratio, sep, minR, grade; }; std::vector<Cand> cs;
    float loopGrade = 0; for (int i = 0; i < n; i++) loopGrade = std::max(loopGrade, fabsf(W.ts[(i + 18) % n].y - W.ts[i].y) / 18.0f);
    float gradeMax = std::max(0.10f, loopGrade * 0.9f);   // no steeper than the track's own road gets
    for (int a = 120; a < n - 200; a += 10) for (int L = 140; L <= 760; L += 10) {
        int b = a + L; if (b >= n - 120 || a < 120) continue;   // clear of the start line (a shortcut may run past other gates: they count it)
        bool bridge = false; for (int k = a - 30; k <= b + 30; k++) { const TS& q = W.ts[((k % n) + n) % n]; if (q.br || q.tun) bridge = true; } if (bridge) continue;
        bool clash = false; for (const World::Branch& o : W.brs) if (b + 60 > o.a && a - 60 < o.b) clash = true; if (clash) continue;
        std::vector<V3> d = W.branchCurve(a, b); float cl = 0; for (size_t i = 0; i + 1 < d.size(); i++) cl += len(d[i + 1] - d[i]);
        float ratio = cl / L; if (ratio > (getenv("FCF_SCANRATIO") ? (float)atof(getenv("FCF_SCANRATIO")) : 0.88f) || ratio < 0.40f) continue;
        float sep = 0, minClear = 1e9f, minR = 1e9f, grade = 0, lowest = 1e9f; float run = 0; float prevH = W.H(d[0].x, d[0].z); V3 prevT = norm(d[1] - d[0]);
        for (size_t i = 1; i < d.size(); i++) {
            V3 p = d[i]; float seg = len(d[i] - d[i - 1]); run += seg;
            float nearAll = 1e9f, nearOwn = 1e9f;
            for (int k = 0; k < n; k += 2) { float dx = W.ts[k].x - p.x, dz = W.ts[k].z - p.z, dd = dx * dx + dz * dz; bool own = k >= a - 25 && k <= b + 25; if (own) nearOwn = std::min(nearOwn, dd); else nearAll = std::min(nearAll, dd); }
            sep = std::max(sep, sqrtf(nearOwn));
            if (run > 30 && cl - run > 30) minClear = std::min(minClear, sqrtf(nearAll));
            float h = W.H(p.x, p.z); lowest = std::min(lowest, h);
            if (i % 30 == 0) { grade = std::max(grade, fabsf(h - prevH) / 18.0f); prevH = h;
                V3 tn = norm(d[std::min(d.size() - 1, i + 1)] - d[i - 1]); float ang = acosf(clampf(dot(tn, prevT), -1, 1)); float dist = 30 * cl / 600; if (ang > 1e-4f) minR = std::min(minR, dist / ang); prevT = tn; }
        }
        for (const V3& k : W.keys) for (const V3& p : d) if (flatDist(k, p) < 30) { minClear = 0; break; }
        for (const Ramp& r : W.ramps) for (const V3& p : d) if (flatDist(V3(r.x, 0, r.z), p) < 30) { minClear = 0; break; }
        static int rj[6];
        if (getenv("FCF_SCANWHY")) {
            if (minClear < 30) rj[0]++;
            else if (sep < 25) rj[1]++;
            else if (lowest < 1.0f) rj[2]++;
            else if (grade > gradeMax) rj[3]++;
            else if (minR < 50) rj[4]++;
            fprintf(stderr, "\rclear %d sep %d water %d grade %d radius %d   ", rj[0], rj[1], rj[2], rj[3], rj[4]);
        }
        if (minClear < 30 || sep < 25 || lowest < 1.0f || grade > gradeMax || minR < 50) continue;
        cs.push_back({ (float)a / n, (float)b / n, L - cl, ratio, sep, minR, grade });
    }
    std::sort(cs.begin(), cs.end(), [](const Cand& x, const Cand& y) { return x.save > y.save; });
    printf("{\"track\":%d,\"n\":%d,\"existing\":%d,\"gradeMax\":%.3f,\"cands\":[", t, n, (int)W.brs.size(), gradeMax);
    for (size_t i = 0; i < cs.size() && i < 5000; i++) printf("%s[%.4f,%.4f,%.0f,%.2f,%.0f,%.0f,%.3f]", i ? "," : "", cs[i].a, cs[i].b, cs[i].save, cs[i].ratio, cs[i].sep, cs[i].minR, cs[i].grade);
    printf("]}\n");
}


// --survey: for making a track's event file. Along the lap (every 40 m of road): the deepest sea within 25-110 m of the
// road, and the tallest building within 12-45 m of it; one JSON line each
static void survey() {
    printf("{\"track\":%d,\"n\":%d,\"sea\":[", W.id, W.n); bool first = true; float acc = 0;
    for (int i = 0; i < W.n; i++) {
        if (i) acc += sqrtf((W.ts[i].x - W.ts[i - 1].x) * (W.ts[i].x - W.ts[i - 1].x) + (W.ts[i].z - W.ts[i - 1].z) * (W.ts[i].z - W.ts[i - 1].z)); if (i && acc < 40) continue; acc = 0;
        const TS& s = W.ts[i]; float bd = 0; V3 bp;
        for (int side = -1; side <= 1; side += 2) for (float lat = 25; lat <= 110; lat += 5) { float x = s.x + s.tz * lat * side, z = s.z - s.tx * lat * side, d = -W.HW(x, z); if (d > bd) { bd = d; bp = V3(x, 0, z); } }
        if (bd > 5) { float tl = std::max(sqrtf(s.tx * s.tx + s.tz * s.tz), 1e-4f); printf("%s[%d,%.0f,%.0f,%.1f,%.0f,%.0f,%.3f,%.3f]", first ? "" : ",", i, bp.x, bp.z, bd, s.x, s.z, s.tx / tl, s.tz / tl); first = false; }
    }
    printf("],\"towers\":["); first = true; acc = 0;
    for (int i = 0; i < W.n; i++) {
        if (i) acc += sqrtf((W.ts[i].x - W.ts[i - 1].x) * (W.ts[i].x - W.ts[i - 1].x) + (W.ts[i].z - W.ts[i - 1].z) * (W.ts[i].z - W.ts[i - 1].z)); if (i && acc < 40) continue; acc = 0;
        const TS& s = W.ts[i]; int best = -1; float bh = 18;
        for (int b = 0; b < (int)W.boxes.size(); b++) { const Box& x = W.boxes[b]; float d = sqrtf((x.cx - s.x) * (x.cx - s.x) + (x.cz - s.z) * (x.cz - s.z)), h = x.top - x.y0; if (d > 12 && d < 45 && h > bh && fall::lotAt(V3(x.cx, x.top, x.cz)) >= 0) { bh = h; best = b; } }
        if (best >= 0) { const Box& x = W.boxes[best]; printf("%s[%d,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f]", first ? "" : ",", i, x.cx, x.cz, x.top, bh, s.x, s.z); first = false; }
    }
    printf("]}\n");
}
