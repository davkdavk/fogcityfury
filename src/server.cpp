// Fog City Fury. Copyright (C) 2026 Dave (davkdavk) and contributors.
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
// License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
// version. It comes with ABSOLUTELY NO WARRANTY. See LICENSE and CREDITS.md.
// SPDX-License-Identifier: GPL-3.0-or-later
// Fog City Fury dedicated server. Headless, no SDL/OpenGL: builds from this file and net.h.
//
// The server owns the session: who is connected, which track is up, the lobby / countdown / race / results cycle,
// finishing order and places. Each client simulates its own car and reports it; the server relays those states to
// everyone 20 times a second. It does not simulate physics (see docs/NETWORK.md for what that implies).
// After the race the top three finishers fight it out on foot (the showdown): the server picks them and where the ring
// goes, starts the countdown once their cars are all in it, closes the ring, hands out the pick-ups (and puts them
// back after a while) and records who went down in what order.
// 6.3 also part of the game itself (FCF_IN_GAME, src/game/lan.h): HOST on the LAN page runs it on a thread, as net::server.
#include "engine/net.h"
#include <cmath>
#include <ctime>
#include <csignal>
#include <cstdarg>
#include <chrono>
#include <string>
#include <algorithm>
#include <vector>
#include <unordered_map>
#ifndef _WIN32
#include <dirent.h>
#endif
#ifdef FCF_IN_GAME
namespace net { namespace server {   // (inside net: its names come before the game's of the same spelling, TRACKS among them)
static void (*inGameUp)(int ok) = nullptr;   // (told once its port is open, or is not)
#endif
using namespace net;

template <class F> static void sortIdx(int* a, int n, F less) { for (int i = 1; i < n; i++) { int v = a[i], j = i - 1; while (j >= 0 && less(v, a[j])) { a[j + 1] = a[j]; j--; } a[j + 1] = v; } }

struct Player { bool bot = false;   // computer-driven: it has no address; the host's game reports it
    bool suspect = false;   // claimed an impossible finish this race
    double loadNote = -99;  // when its game last said it was building a track (F_LOADING): it is given LOAD_GRACE seconds
    bool used = false; sockaddr_in addr; char name[NAMELEN + 1]; double lastHeard = 0; CarState s; bool ready = false, racing = false, finished = false; double finishT = 0; int finishOrder = 0; uint32_t seq = 0;
    uint8_t have = 255; int chunkNext = 0, evNext = 0;         // the custom track its game has; the next piece of the current one to send it; of its event file
    bool footOn = false; FootState foot; uint32_t footSeq = 0; double footHeard = -9; };   // roam: its player on foot
static Player P[MAXP];
// wxMode 1: a new random weather for every race
static int sock = -1, track = 0, laps = 3, weather = 0, wxMode = 0, finishCount = 0; static Phase phase = LOBBY; static double phaseT = -1, raceT = 0, firstFinish = -1, readySince = -1;
static double cfgCountdown = 5, cfgResults = 12, cfgLobby = 0, cfgFinish = 45, cfgTimeout = 5; static double cfgSite = -1; static int cfgBots = BOTS, sdHost = -1; static bool quiet = false, fixedTrack = false, cfgShowdown = true; static volatile bool running = true;
// the showdown: slots are in podium order
struct Slot { int player = -1; bool heard = false, alive = false; int place = 0, kills = 0; uint32_t seq = 0; FootState s; };
// custom tracks (--tracks DIR): their files' text, sent to the games that need them. Track ids TRACKS and up
struct CustomTrack { std::string name, text; uint32_t crc = 0; bool shared = false; double added = 0; }; static std::vector<CustomTrack> CT;   // shared: a player's (C_TRACK), never in the rotation
static int nTracks() { return TRACKS + (int)CT.size(); }
// Event files (events.h: the race director's script for a track): read from --events DIR (default events/ beside the
// server, if there is one) as trackN.fcfe for a built-in track and <name>.fcfe for a custom one (or beside the custom
// track's file). The current track's goes out in pieces (S_EVENTS); a track with none sends nothing, and the games use
// what they have built in.
struct EvFile { std::string text; uint32_t crc = 0; }; static std::unordered_map<int, EvFile> EV;

static bool readText(const std::string& p, std::string& out) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; char b[1024]; size_t k; out.clear(); while ((k = fread(b, 1, sizeof b, f)) > 0 && out.size() <= (size_t)TRACKFILE_MAX) out.append(b, k); fclose(f); return true; }
static void loadEvents(const char* dir, const char* tracksDir) {
    for (int t = 0; t < nTracks(); t++) {
        std::string body, p; bool got = false;
        if (t < TRACKS) got = dir && readText(std::string(dir) + "/track" + std::to_string(t) + ".fcfe", body);
        else { std::string n = CT[t - TRACKS].name; if (n.size() > 5) n = n.substr(0, n.size() - 5);
            got = (dir && readText(std::string(dir) + "/" + n + ".fcfe", body)) || (tracksDir && readText(std::string(tracksDir) + "/" + n + ".fcfe", body)); }
        if (!got || body.empty()) continue;
        if (body.size() > (size_t)TRACKFILE_MAX) { printf("skipping the event file for track %d: over %d bytes\n", t, TRACKFILE_MAX); continue; }
        EvFile e; e.text = body; e.crc = crc32(body.data(), (int)body.size()); EV[t] = e; printf("  events for track %d (%d bytes)\n", t, (int)body.size());
    }
}
static void loadTracks(const char* dir) {
#ifndef _WIN32
    std::vector<std::string> names; if (DIR* dp = opendir(dir)) { while (dirent* e = readdir(dp)) { std::string n = e->d_name; if (n.size() > 5 && n.compare(n.size() - 5, 5, ".fcft") == 0) names.push_back(n); } closedir(dp); }
    std::sort(names.begin(), names.end());
    for (const std::string& n : names) { if ((int)CT.size() >= MAXCT) break; FILE* f = fopen((std::string(dir) + "/" + n).c_str(), "rb"); if (!f) continue;
        CustomTrack t; t.name = n; char b[1024]; size_t k; while ((k = fread(b, 1, sizeof b, f)) > 0 && t.text.size() <= (size_t)TRACKFILE_MAX) t.text.append(b, k); fclose(f);
        if (t.text.size() > (size_t)TRACKFILE_MAX || t.text.compare(0, 4, "fcft") != 0) { printf("skipping %s: not a track file, or over %d bytes\n", n.c_str(), TRACKFILE_MAX); continue; }
        t.crc = crc32(t.text.data(), (int)t.text.size()); CT.push_back(t); }
#else
    (void)dir; printf("--tracks: not on Windows yet\n");
#endif
}
static const char* trackName(int t) { static const char* B[TRACKS] = { "HILLTOP HEIGHTS", "BAYSIDE BREAKER", "SUMMIT SWITCHBACKS", "MIDNIGHT MILE", "HARBOUR DEEP", "LAGOON LOOP", "TWIN ISLES" }; if (t == SPACE) return "SPACE RING"; return t < TRACKS ? B[t] : CT[t - TRACKS].name.c_str(); }
// roam (--roam): the mini Wardens as the host's game last reported them, and the last hits on them
// tracks shared by players (C_TRACK): the pieces so far, by player; wantTrack: the track to move to as soon as we are in the lobby
struct Upload { uint32_t crc = 0; int total = 0; std::string data; std::vector<uint8_t> got; }; static Upload UP[MAXP]; static bool cfgUploads = true;
// the vote on a shared track: open in the lobby for VOTE_TIME seconds (or until everyone has answered); it passes if more
// say yes than no (the sharer is a yes). Then the lobby moves to it for one race, and afterwards back to returnTrack
static const double VOTE_TIME = 20;
static struct { bool open = false; int track = -1, by = -1; double left = 0, closedT = -9; bool passed = false; uint8_t ans[MAXP] = {}; char byName[NAMELEN + 1] = ""; } vote;
static int pendTrack = -1, pendBy = -1, returnTrack = -1;
// the space race (a roam server): spaceT counts down the ten seconds after someone parks under the golden UFO (-1: not
// counting); spaceRace: we are in it (the track is SPACE; returnTrack is where we go back to); spaceEnd: when it ended
static double spaceT = -1, spaceEnd = -99; static bool spaceRace = false; static const double SPACE_WAIT = 10;   // pend: a shared track waiting for its vote (in the lobby)
// the next track in the rotation (the server's own and --tracks ones; never a shared one)
static int nextTrack(int t, bool customOnly) { int n = nTracks(); for (int k = 0; k < n; k++) { t = (t + 1) % n; if (t >= TRACKS && CT[t - TRACKS].shared) continue; if (customOnly && t < TRACKS) continue; return t; } return t; }
static bool cfgRoam = false; static double cfgRoamMinutes = 0, roamT = 0; static MiniState M[MINIS]; static int nMinis = 0; static MiniHit H[HITS]; static uint16_t hitSeq = 0;
static Slot S[SD_FIGHT]; static SdStage sdStage = SD_DRIVE; static double sdT = 0, sdRing = SD_RING0, Dback[SD_DROPS]; static float sdSite[3] = {}; static SiteKind sdSiteKind = SITE_UNKNOWN; static int sdFighters = 0, sdWinner = -1, sdDrops = 0; static SdDrop D[SD_DROPS];
static int sdAlive() { int n = 0; for (auto& q : S) if (q.player >= 0 && q.alive) n++; return n; }
static int slotOf(int player) { for (int k = 0; k < SD_FIGHT; k++) if (S[k].player == player) return k; return -1; }

static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static void say(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void say(const char* fmt, ...) { if (quiet) return; va_list ap; va_start(ap, fmt); vprintf(fmt, ap); va_end(ap); printf("\n"); fflush(stdout); }
static int count() { int c = 0; for (auto& p : P) if (p.used && !p.bot) c++; return c; }   // people (bots are not counted)
// the player whose game drives the bots: the first person in the race (else the first person here)
static int host() { for (int i = 0; i < MAXP; i++) if (P[i].used && !P[i].bot && P[i].racing) return i; for (int i = 0; i < MAXP; i++) if (P[i].used && !P[i].bot) return i; return -1; }
static void removeBots() { for (auto& p : P) if (p.used && p.bot) p.used = false; }
static void addBots() {   // fill the grid with up to cfgBots computer-driven cars
    static const char* NAME[BOTS] = { "VEGA", "MOSS", "KATO", "REYES" }; removeBots(); int people = count();
    for (int k = 0, i = 0; k < cfgBots && k < MAXP - people; k++) { while (i < MAXP && P[i].used) i++; if (i >= MAXP) break;
        Player& p = P[i]; p = Player(); p.used = true; p.bot = true; memset(&p.addr, 0, sizeof p.addr); snprintf(p.name, sizeof p.name, "%s", NAME[k]); memset(&p.s, 0, sizeof p.s); p.s.car = (uint8_t)((k + 1) % CARS); p.s.paint = (uint8_t)((k * 2 + 3) % PAINTS); }
}

// 2.9.9.3 the weather in a track's event file, played here, so everyone in the lobby gets the same sky at the same
// moment (the games play every other event themselves). A weather event ("wx storm  over 30") set off by a lap
// starting, a race time, or a line across the road goes off when the leading car gets there; the snapshot carries
// the weather in its low two bits and the turn's length (in 2 s steps) in the six above, which older games ignore.
struct WxLine { std::string id; float ax, az, bx, bz; };
struct WxEv { int wx = 0; float over = 12, delay = 0, time = 0; uint32_t laps = 0; int on = 0; std::string line; bool fired = false; double at = -1; };   // on: 0 lap, 1 time, 2 a line
static std::vector<WxLine> wxLines; static std::vector<WxEv> wxEvs; static int wxTrack = -1, cfgWeather = 0; static float wxOver = 0; static bool wxScripted = false;
static float wxPX[MAXP], wxPZ[MAXP]; static bool wxPOk[MAXP];
static void wxLoad(int t) {
    wxLines.clear(); wxEvs.clear(); wxTrack = t;
    auto it = EV.find(t); if (it == EV.end()) return;
    const std::string& txt = it->second.text; size_t a = 0;
    while (a < txt.size()) {
        size_t e = txt.find('\n', a); if (e == std::string::npos) e = txt.size(); std::string ln = txt.substr(a, e - a); a = e + 1;
        std::vector<std::string> w; size_t i = 0;
        while (i < ln.size()) { while (i < ln.size() && isspace((unsigned char)ln[i])) i++; if (i >= ln.size() || ln[i] == '#') break; size_t j = i; while (j < ln.size() && !isspace((unsigned char)ln[j])) j++; w.push_back(ln.substr(i, j - i)); i = j; }
        if (w.size() >= 6 && w[0] == "line") { wxLines.push_back({ w[1], (float)atof(w[2].c_str()), (float)atof(w[3].c_str()), (float)atof(w[4].c_str()), (float)atof(w[5].c_str()) }); continue; }
        if (w.size() < 3 || w[0] != "event" || w[2] != "weather") continue;
        WxEv v; bool ok = true;
        for (size_t k = 3; k < w.size(); k++) {
            const std::string& x = w[k]; bool more = k + 1 < w.size();
            if (x == "wx" && more) { const std::string& n = w[++k]; v.wx = n == "rain" ? 1 : n == "fog" ? 2 : n == "storm" ? 3 : 0; }
            else if (x == "over" && more) v.over = std::max(0.5f, (float)atof(w[++k].c_str()));
            else if (x == "delay" && more) v.delay = std::max(0.0f, (float)atof(w[++k].c_str()));
            else if (x == "laps" && more) { std::string m = w[++k]; if (m != "all") for (size_t q = 0; q < m.size();) { int l = atoi(m.c_str() + q); if (l >= 1 && l <= 32) v.laps |= 1u << (l - 1); size_t c = m.find(',', q); if (c == std::string::npos) break; q = c + 1; } }
            else if (x == "on" && more) { const std::string& o = w[++k]; if (o == "lap") v.on = 0; else if (o == "time" && k + 1 < w.size()) { v.on = 1; v.time = (float)atof(w[++k].c_str()); } else if (o == "after") ok = false; else { v.on = 2; v.line = o; } }
        }
        if (ok) wxEvs.push_back(v);
    }
    if (!wxEvs.empty()) say("track %d: %d weather events from its file", t, (int)wxEvs.size());
}
static bool wxCross(float px, float pz, float cx, float cz, const WxLine& l) {   // the move p->c crosses the line a-b
    auto side = [](float ax, float az, float bx, float bz, float x, float z) { return (bx - ax) * (z - az) - (bz - az) * (x - ax); };
    float d1 = side(l.ax, l.az, l.bx, l.bz, px, pz), d2 = side(l.ax, l.az, l.bx, l.bz, cx, cz), d3 = side(px, pz, cx, cz, l.ax, l.az), d4 = side(px, pz, cx, cz, l.bx, l.bz);
    return ((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0));
}
// the sky the track's file starts its race in: its weather event set off by lap 1 starting, with no delay (-1 none)
static int wxFirst() { if (wxTrack != track) wxLoad(track); for (auto& e : wxEvs) if (e.on == 0 && e.delay <= 0 && (e.laps & 1u)) return e.wx; return -1; }
static void wxStart() {   // a race starts: every weather event unfired, and the sky the file starts in, there already (no turn to it)
    if (wxTrack != track) wxLoad(track);
    for (auto& e : wxEvs) { e.fired = false; e.at = -1; }
    for (int i = 0; i < MAXP; i++) wxPOk[i] = false;
    wxOver = 0;
    for (auto& e : wxEvs) if (e.on == 0 && e.delay <= 0 && (e.laps & 1u)) { e.fired = true; weather = e.wx; wxScripted = true; break; }
}
static void wxStep() {   // in the race
    if (wxTrack != track) wxLoad(track);
    if (wxEvs.empty()) return;
    int lead = -1; float best = -1e30f; for (int i = 0; i < MAXP; i++) if (P[i].used && P[i].racing && !P[i].bot && P[i].s.progress > best) { best = P[i].s.progress; lead = i; }
    int lap = lead >= 0 ? std::max(1, (int)P[lead].s.lap) : 1;
    auto onLap = [](const WxEv& e, int l) { return !e.laps || (l >= 1 && l <= 32 && (e.laps >> (l - 1) & 1)); };
    for (auto& e : wxEvs) {
        if (e.fired) continue;
        bool go = false;
        if (e.on == 0) go = onLap(e, lap);
        else if (e.on == 1) go = raceT >= e.time && onLap(e, lap);
        else for (auto& l : wxLines) if (l.id == e.line) for (int i = 0; i < MAXP && !go; i++) if (P[i].used && P[i].racing && !P[i].bot && wxPOk[i] && onLap(e, std::max(1, (int)P[i].s.lap)) && wxCross(wxPX[i], wxPZ[i], P[i].s.x, P[i].s.z, l)) go = true;
        if (go) { e.fired = true; e.at = raceT + e.delay; }
    }
    for (auto& e : wxEvs) if (e.at >= 0 && raceT >= e.at) { e.at = -1; weather = e.wx; wxOver = e.over; wxScripted = true; say("weather %d over %.0f s (lap %d)", weather, (double)e.over, lap); }
    for (int i = 0; i < MAXP; i++) { wxPOk[i] = P[i].used && P[i].racing; wxPX[i] = P[i].s.x; wxPZ[i] = P[i].s.z; }
}
static const char* phaseName(Phase p) { static const char* n[6] = { "LOBBY", "COUNTDOWN", "RACE", "RESULTS", "SHOWDOWN", "ROAM" }; return n[p]; }

static void setPhase(Phase p, double t) {
    if (p == LOBBY) { if (wxScripted && !wxMode) weather = cfgWeather; wxScripted = false; wxOver = 0;   // (2.9.9.3 after a scripted sky, however the race ended: the lobby's own)
        int f = wxFirst(); if (f >= 0) { weather = f; wxScripted = true; } }   // (but a track whose file starts its race in a sky waits in it)
    phase = p; phaseT = t; say("phase %s  track %d (%s)  weather %d  players %d", phaseName(p), track, trackName(track), weather, count());
    if (p == ROAM) { removeBots(); roamT = 0; nMinis = 0; for (auto& q : P) { q.racing = q.used; q.footOn = false; } }
    if (p == LOBBY) { removeBots(); readySince = -1; for (auto& q : P) { q.ready = false; q.racing = false; q.finished = false; } }
    if (p == COUNTDOWN) { wxStart(); addBots(); sdFighters = 0; finishCount = 0; firstFinish = -1; raceT = 0; for (auto& q : P) { q.racing = q.used; q.finished = false; q.suspect = false; q.finishT = 0; q.finishOrder = 0; } }
    if (p == RESULTS) {
        say("results:"); int order[MAXP], n = 0; for (int i = 0; i < MAXP; i++) if (P[i].used && P[i].racing) order[n++] = i;
        sortIdx(order, n, [](int a, int b) { if (P[a].finished != P[b].finished) return P[a].finished; return P[a].finished ? P[a].finishOrder < P[b].finishOrder : P[a].s.progress > P[b].s.progress; });
        for (int k = 0; k < n; k++) { const Player& q = P[order[k]]; if (q.finished) say("  %d. %-16s %.2f s", k + 1, q.name, q.finishT); else say("  %d. %-16s DNF", k + 1, q.name); }
        if (sdFighters) { say("showdown:"); for (int pl = 1; pl <= SD_FIGHT; pl++) for (auto& q : S) if (q.player >= 0 && q.place == pl) say("  %d. %-16s %d down", pl, P[q.player].name, q.kills); }
    }
}
// back from a race nobody is left in, or from its results: from space, to the track we were on; a roam server roams again
static void backToRest() {
    if (spaceRace) { spaceRace = false; spaceEnd = now(); if (returnTrack >= 0) { track = returnTrack; returnTrack = -1; } }
    setPhase(cfgRoam ? ROAM : LOBBY, -1);
}
// the race is over: the first three across the line go into the showdown. False if there are not two of them
static bool startShowdown() {
    int order[MAXP], n = 0; for (int i = 0; i < MAXP; i++) if (P[i].used && P[i].racing && P[i].finished) order[n++] = i;
    sortIdx(order, n, [](int a, int b) { return P[a].finishOrder < P[b].finishOrder; });
    sdFighters = 0; if (!cfgShowdown || n < 2) return false;
    for (int k = 0; k < SD_FIGHT; k++) { S[k] = Slot(); memset(&S[k].s, 0, sizeof S[k].s); if (k < n) { S[k].player = order[k]; S[k].alive = true; sdFighters++; } }
    sdStage = SD_DRIVE; sdT = 0; sdRing = SD_RING0; sdWinner = -1; sdDrops = 0; memset(D, 0, sizeof D); memset(Dback, 0, sizeof Dback);
    sdSite[0] = sdSite[1] = sdSite[2] = 0; sdSiteKind = SITE_UNKNOWN;   // the winner's game chooses the place (the server has no map), unless --showdown-site fixes it
    if (cfgSite >= 0) { sdSite[0] = (float)cfgSite; sdSiteKind = SITE_ROAD; }
    sdHost = host(); setPhase(SHOWDOWN, 0); for (int k = 0; k < sdFighters; k++) say("  fighter %d: %s", k + 1, P[S[k].player].name);
    return true;
}
static void sdDown(int k, int by) {   // slot k is out: placed behind everyone still standing
    Slot& q = S[k]; if (!q.alive) return; q.place = sdAlive(); q.alive = false;
    if (by >= 0 && by < SD_FIGHT && by != k && S[by].player >= 0) S[by].kills++;
    say("showdown: %s is down (%d left)", P[q.player].name, sdAlive());
}
static void stepShowdown(double dt) {
    sdT += dt;
    for (int k = 0; k < SD_FIGHT; k++) if (S[k].player >= 0 && S[k].alive && !P[S[k].player].used) sdDown(k, -1);   // left the server
    if (host() != sdHost) { sdHost = host(); for (int k = 0; k < SD_FIGHT; k++) if (S[k].player >= 0 && S[k].alive && P[S[k].player].bot) sdDown(k, -1); }   // the bots' host has gone: so have they
    if (sdSiteKind == SITE_UNKNOWN && sdT >= SD_SITE_WAIT) { sdSite[0] = (float)(0.25 + 0.45 * (rand() / (RAND_MAX + 1.0))); sdSiteKind = SITE_ROAD; say("showdown: no place from the winner, using the road"); }
    if (sdStage == SD_DRIVE) {   // the countdown starts when every fighter's car is in the ring (or they have had long enough)
        bool all = true; for (auto& q : S) if (q.player >= 0 && q.alive && !(q.heard && (q.s.flags & FF_ARRIVED))) all = false;
        if (all || sdT >= SD_DRIVE_MAX) { sdStage = SD_PREP; sdT = 0; say("showdown: all in the ring"); }
    }
    else if (sdStage == SD_PREP) { if (sdT >= SD_PREP_LEN) { sdStage = SD_LIVE; sdT = 0; say("showdown: fight (%d pick-ups)", sdDrops); } }
    else if (sdStage == SD_LIVE) {
        for (int k = 0; k < SD_FIGHT; k++) { Slot& q = S[k]; if (q.player < 0 || !q.alive || !q.heard) continue;
            if (!(q.s.flags & FF_ALIVE)) sdDown(k, q.s.killedBy == NOBODY ? -1 : q.s.killedBy); }
        // the ring: with three it closes slowly, then hard once two are left; a two-way fight closes all the way in its own time
        double u = std::min(1.0, sdT / (sdFighters >= 3 ? SD_SHRINK : SD_SHRINK * 1.3)), tgt = sdFighters >= 3 ? (sdAlive() <= 2 ? SD_RING_END : SD_RING0 + (SD_RING_MID - SD_RING0) * u) : SD_RING0 + (SD_RING_END - SD_RING0) * u;
        sdRing += std::max((tgt - sdRing) * (1 - exp(-0.9 * dt)), -(double)SD_CLOSE_MAX * dt);   // (never faster than you can run in)
        if (sdT > SD_MAX_FIGHT) while (sdAlive() > 1) { int w = -1; for (int k = 0; k < SD_FIGHT; k++) if (S[k].player >= 0 && S[k].alive && (w < 0 || S[k].s.hp < S[w].s.hp)) w = k; sdDown(w, -1); }   // out of time: the healthiest takes it
        if (sdAlive() <= 1) {
            sdWinner = -1; for (int k = 0; k < SD_FIGHT; k++) if (S[k].player >= 0 && S[k].alive) { sdWinner = k; S[k].place = 1; }
            if (sdWinner < 0) for (int k = 0; k < SD_FIGHT; k++) if (S[k].player >= 0 && S[k].place == 1) sdWinner = k;
            sdStage = SD_OVER; sdT = 0; say("showdown: %s takes it", sdWinner >= 0 ? P[S[sdWinner].player].name : "nobody");
        }
    } else if (sdT >= SD_OVER_LEN) setPhase(RESULTS, cfgResults);
    // pick-ups: the first live fighter to claim one has it; it is back on the ground SD_RESPAWN seconds later
    for (int i = 0; i < sdDrops; i++) if (D[i].owner != NOBODY) { Dback[i] -= dt; if (Dback[i] <= 0) D[i].owner = NOBODY; }
    for (int i = 0; i < sdDrops; i++) if (D[i].owner == NOBODY) for (int k = 0; k < SD_FIGHT; k++) if (S[k].player >= 0 && S[k].alive && S[k].heard && (S[k].s.claim >> i & 1)) { D[i].owner = (uint8_t)k; Dback[i] = SD_RESPAWN * (D[i].kind == SD_SLOW_KIND ? 3 : 1); break; }
}
static void sendShowdown(uint32_t tick) {
    Showdown m; memset(&m, 0, sizeof m); m.h = header(S_SHOWDOWN, 0xFF); m.tick = tick; m.stage = sdStage; m.stageT = (float)sdT; m.ring = (float)sdRing; memcpy(m.site, sdSite, sizeof sdSite); m.siteKind = sdSiteKind; m.winner = sdWinner < 0 ? NOBODY : (uint8_t)sdWinner; m.ndrops = (uint8_t)sdDrops;
    for (int k = 0; k < SD_FIGHT; k++) { const Slot& q = S[k]; m.fighter[k] = q.player < 0 ? NOBODY : (uint8_t)q.player; m.place[k] = (uint8_t)q.place; m.kills[k] = (uint8_t)q.kills; m.f[k] = q.s; if (!q.alive) m.f[k].flags &= ~FF_ALIVE; }
    memcpy(m.d, D, sizeof D);
    for (int i = 0; i < MAXP; i++) if (P[i].used && !P[i].bot) sendTo(sock, P[i].addr, &m, sizeof m);
}
static char serverName[24] = "FOG CITY FURY SERVER";   // --name: shown in the game's server list
// ---- hardening ----
// cfgRate: packets a second each address may send (bursts to twice that; each IP four times as many), the rest dropped
// unread. cfgPerIp: players from one IP (a household behind one router; loopback is exempt unless --per-ip is given).
// cfgShareGap: seconds between tracks shared from one IP. cfgSharedMax: shared tracks kept (then the oldest not in use
// goes). cfgMinLap: a finish sooner than this many seconds a lap is not believed (the game says when it has finished)
static double cfgRate = 150, cfgShareGap = 120, cfgMinLap = 12; static int cfgPerIp = 4, cfgSharedMax = 200; static bool perIpLoopback = false;
static long dropped = 0;
struct Bucket { double tokens, last; }; static std::unordered_map<uint64_t, Bucket> rateAddr, rateIp; static std::unordered_map<uint32_t, double> lastShare;
static bool allow(std::unordered_map<uint64_t, Bucket>& m, uint64_t key, double rate, double t) {
    auto it = m.find(key); if (it == m.end()) { if (m.size() > 50000) m.clear(); it = m.emplace(key, Bucket{ rate * 2, t }).first; }
    Bucket& b = it->second; b.tokens = std::min(rate * 2, b.tokens + (t - b.last) * rate); b.last = t; if (b.tokens < 1) return false; b.tokens -= 1; return true;
}
static bool loopback(const sockaddr_in& a) { return (ntohl(a.sin_addr.s_addr) >> 24) == 127; }
static void cleanName(std::string& n, size_t maxLen) { if (n.size() > maxLen) n.resize(maxLen); for (char& c : n) if (c < 32 || c > 126) c = '?'; if (n.empty()) n = "SHARED TRACK"; }
static void drop(int i, const char* why) { say("player %d (%s) left: %s", i, P[i].name, why); P[i].used = false; }

static void stampFinish(Player& p, int who, uint8_t flags) {   // first report of a finish: the server stamps the time and order
    if (phase != RACE || !p.racing || p.finished || !(flags & F_FINISHED) || p.s.lap <= laps) return;
    if (raceT < laps * cfgMinLap) { if (!p.suspect) say("player %d (%s) claimed a finish after %.1f s: not believed", who, p.name, raceT); p.suspect = true; return; }   // (it is never believed this race)
    p.finished = true; p.finishT = raceT; p.finishOrder = ++finishCount; if (firstFinish < 0) firstFinish = raceT;
    say("player %d (%s) finished %d in %.2f s", who, p.name, p.finishOrder, p.finishT);
}
static void handle(const uint8_t* buf, int len, const sockaddr_in& from, double t) {
    if (!valid(buf, len, sizeof(Header))) return;
    Header h; memcpy(&h, buf, sizeof h);
    if (h.type == C_QUERY) {   // server browser: say what is running here (to any version; the reply is shorter than the question)
        if (len < (int)sizeof(Query)) return; Query q; memcpy(&q, buf, sizeof q);
        Info in; memset(&in, 0, sizeof in); in.h = header(S_INFO, 0xFF); in.nonce = q.nonce; in.track = (uint8_t)track; in.laps = (uint8_t)laps; in.phase = phase; in.weather = (uint8_t)weather; in.count = (uint8_t)count(); in.maxp = MAXP;
        snprintf(in.name, sizeof in.name, "%s", serverName); sendTo(sock, from, &in, sizeof in); return;
    }
    if (h.proto != PROTO) { Reject r; r.h = header(S_REJECT, 0xFF); r.reason = R_VERSION; sendTo(sock, from, &r, sizeof r); return; }
    int who = -1; for (int i = 0; i < MAXP; i++) if (P[i].used && !P[i].bot && sameAddr(P[i].addr, from)) who = i;
    if (h.type == C_JOIN && len >= (int)sizeof(Join)) {
        Join j; memcpy(&j, buf, sizeof j);
        if (who < 0) {
            int same = 0; for (auto& q : P) if (q.used && !q.bot && q.addr.sin_addr.s_addr == from.sin_addr.s_addr) same++;
            if (same >= cfgPerIp && (perIpLoopback || !loopback(from))) { Reject r; r.h = header(S_REJECT, 0xFF); r.reason = R_FULL; sendTo(sock, from, &r, sizeof r); return; }   // (as full: for that address it is)
            for (int i = 0; i < MAXP && who < 0; i++) if (!P[i].used) who = i;
            if (who < 0) { Reject r; r.h = header(S_REJECT, 0xFF); r.reason = R_FULL; sendTo(sock, from, &r, sizeof r); return; }
            Player& p = P[who]; p = Player(); p.used = true; p.addr = from; memcpy(p.name, j.name, NAMELEN); p.name[NAMELEN] = 0;
            for (char* c = p.name; *c; c++) if (*c < 32 || *c > 126) *c = '?';
            if (!p.name[0]) snprintf(p.name, sizeof p.name, "PLAYER %d", who + 1);
            memset(&p.s, 0, sizeof p.s); p.s.car = j.car % CARS; p.s.paint = j.paint % PAINTS;
            p.racing = phase == COUNTDOWN || phase == ROAM;   // joining during the countdown still makes the grid; roam: you are straight in
            say("player %d (%s) joined from %s:%d", who, p.name, inet_ntoa(from.sin_addr), ntohs(from.sin_port));
        }
        P[who].lastHeard = t;
        Welcome w; w.h = header(S_WELCOME, 0xFF); w.yourId = (uint8_t)who; w.track = (uint8_t)track; w.laps = (uint8_t)laps; w.phase = phase; w.weather = (uint8_t)weather; sendTo(sock, from, &w, sizeof w);
    } else if (h.type == C_TRACK && cfgUploads && who >= 0 && h.id == who && len >= (int)(sizeof(TrackChunk) - CHUNK)) {
        TrackChunk m; memset(&m, 0, sizeof m); memcpy(&m, buf, std::min(len, (int)sizeof m)); P[who].lastHeard = t;
        if (m.total == 0 || m.total > TRACKFILE_MAX || m.nchunks != (m.total + CHUNK - 1) / CHUNK || m.chunk >= m.nchunks || m.chunk * CHUNK + m.len > m.total || len < (int)(sizeof m - CHUNK + m.len)) return;
        Upload& u = UP[who]; if (u.crc != m.crc || u.total != m.total) { u.crc = m.crc; u.total = m.total; u.data.assign(m.total, 0); u.got.assign(m.nchunks, 0); }
        memcpy(&u.data[m.chunk * CHUNK], m.data, m.len); u.got[m.chunk] = 1;
        for (uint8_t g : u.got) if (!g) return;
        bool good = crc32(u.data.data(), u.total) == u.crc && u.data.compare(0, 5, "fcft ") == 0 && u.data.find("\nroad") != std::string::npos; int k = -1;
        uint32_t ip = from.sin_addr.s_addr; auto ls = lastShare.find(ip); int reuse = -1;
        bool again = false; for (const CustomTrack& c : CT) if (c.shared && c.crc == u.crc && c.text == u.data) again = true;   // (its game sends it a few times over: the copies are not new shares)
        if (good && ls != lastShare.end() && t - ls->second < cfgShareGap) { if (!again) say("%s shared again too soon: ignored", P[who].name); good = false; }   // (a copy of the one it just shared: quietly)
        if (good) { lastShare[ip] = t; if (lastShare.size() > 5000) lastShare.clear(); }
        if (good) { for (size_t i = 0; i < CT.size(); i++) if (CT[i].crc == u.crc && CT[i].text == u.data) k = (int)i;
            if (k < 0) {   // full: the oldest shared track that is not in play makes room (track ids are one byte: 255 at most)
                int nShared = 0, old = -1; reuse = -1; for (size_t i = 0; i < CT.size(); i++) if (CT[i].shared) { nShared++; int id = TRACKS + (int)i; if (id != track && id != vote.track && id != pendTrack && id != returnTrack && (old < 0 || CT[i].added < CT[old].added)) old = (int)i; }
                // The new one takes its place and its id (ids never move, or games would mix up the tracks they have). A game that
                // had the old one under that id and is still connected could be confused; that takes cfgSharedMax shares first
                if ((nShared >= cfgSharedMax || TRACKS + (int)CT.size() > 254) && old >= 0) { say("dropping the oldest shared track (%s) to make room", CT[old].name.c_str()); reuse = old; }
            }
            if (k < 0 && (reuse >= 0 || TRACKS + (int)CT.size() <= 254)) { CustomTrack c; c.shared = true; c.added = t; char nm[NAMELEN + 16]; snprintf(nm, sizeof nm, "%.*s'S TRACK", NAMELEN, P[who].name); c.name = nm;
                size_t a = u.data.find("\nname");
                if (a != std::string::npos) {
                    a = u.data.find_first_not_of(" \t", a + 5);
                    size_t e = u.data.find('\n', a);
                    if (a != std::string::npos && e != std::string::npos && e > a) c.name = u.data.substr(a, std::min(e - a, (size_t)32));
                }
                cleanName(c.name, 23);
                c.text = u.data;
                c.crc = u.crc;
                if (reuse >= 0) {
                    CT[reuse] = c;
                    k = reuse;
                } else {
                    CT.push_back(c);
                    k = (int)CT.size() - 1;
                }
                say("%s shared a track (%d bytes): track %d, %s", P[who].name, u.total, TRACKS + k, CT[k].name.c_str());
            }
        }
        if (k >= 0 && TRACKS + k != track && !vote.open) { pendTrack = TRACKS + k; pendBy = who; say("%s shared track %d: the lobby votes on it", P[who].name, TRACKS + k); }
        u = Upload();
    } else if (h.type == C_SPACE && who >= 0 && h.id == who) {   // parked under the golden UFO: everyone to space in ten seconds
        P[who].lastHeard = t;
        if (phase == ROAM && spaceT < 0 && !spaceRace && t - spaceEnd > 15) { spaceT = SPACE_WAIT; say("%s found the golden UFO: everyone to space in %.0f s", P[who].name, SPACE_WAIT); }
    } else if (h.type == C_VOTE && len >= (int)sizeof(VoteMsg) && who >= 0 && h.id == who) {
        VoteMsg m; memcpy(&m, buf, sizeof m); P[who].lastHeard = t;
        if (vote.open && m.track == vote.track && (m.answer == 1 || m.answer == 2) && who != vote.by) vote.ans[who] = m.answer;
    } else if (h.type == C_STATE && len >= (int)sizeof(State) && who >= 0 && h.id == who) {
        State st; memcpy(&st, buf, sizeof st); Player& p = P[who]; p.lastHeard = t;
        if (st.s.flags & F_LOADING) p.loadNote = t;
        if (!sane(st.s)) return;   // garbled numbers: keep the last good state rather than pass them on
        if (st.seq < p.seq && p.seq - st.seq < 100000) return;   // out-of-order datagram
        p.seq = st.seq;
        const float* f = &st.s.x; for (int k = 0; k < 10; k++) if (!std::isfinite(f[k])) return;   // refuse NaN / inf positions
        if (!std::isfinite(st.s.progress) || !std::isfinite(st.s.finishT)) return;
        uint8_t flags = st.s.flags & (F_READY | F_BRAKING | F_DEAD | F_FINISHED | F_NITRO); p.s = st.s; p.s.car %= CARS; p.s.paint %= PAINTS; p.have = st.have;
        if (phase == LOBBY) p.ready = flags & F_READY;
        stampFinish(p, who, flags); p.s.flags = flags;
    } else if (h.type == C_BOTS && len >= (int)sizeof(Bots) && who >= 0 && h.id == who && who == host()) {   // the host's game reports the bots' cars
        Bots m; memcpy(&m, buf, sizeof m); P[who].lastHeard = t;
        for (int k = 0; k < m.n && k < BOTS; k++) {
            int id = m.b[k].id; if (id >= MAXP || !P[id].used || !P[id].bot) continue; Player& p = P[id]; CarState cs = m.b[k].s;
            const float* f = &cs.x; bool ok = std::isfinite(cs.progress); for (int i = 0; i < 10; i++) if (!std::isfinite(f[i])) ok = false; if (!ok) continue;
            if (m.seq < p.seq && p.seq - m.seq < 100000) continue; p.seq = m.seq; p.lastHeard = t;
            uint8_t flags = cs.flags & (F_BRAKING | F_DEAD | F_FINISHED | F_NITRO), car = p.s.car, paint = p.s.paint; p.s = cs; p.s.car = car; p.s.paint = paint; stampFinish(p, id, flags); p.s.flags = flags;
        }
    } else if (h.type == C_BOTFOOT && len >= (int)sizeof(BotFoot) && who >= 0 && h.id == who && who == host() && phase == SHOWDOWN) {   // ...and their bodies
        BotFoot m; memcpy(&m, buf, sizeof m); P[who].lastHeard = t;
        for (int j = 0; j < m.n && j < SD_FIGHT; j++) {
            int k = m.f[j].slot; if (k >= SD_FIGHT || S[k].player < 0 || !P[S[k].player].bot) continue;
            const float* f = &m.f[j].s.x; bool ok = true; for (int i = 0; i < 6; i++) if (!std::isfinite(f[i])) ok = false; if (!ok) continue;
            if (S[k].heard && m.seq < S[k].seq && S[k].seq - m.seq < 100000) continue; S[k].seq = m.seq; S[k].s = m.f[j].s; S[k].heard = true;
        }
    } else if (h.type == C_FOOT && len >= (int)sizeof(Foot) && who >= 0 && h.id == who && (phase == ROAM || phase == RACE || phase == RESULTS)) {   // their player on foot (3.6.10.13 in a race and on its results too)
        Foot ft; memcpy(&ft, buf, sizeof ft); Player& p = P[who]; p.lastHeard = t;
        if (ft.seq < p.footSeq && p.footSeq - ft.seq < 100000) return; const float* f = &ft.s.x; for (int i = 0; i < 6; i++) if (!std::isfinite(f[i])) return;
        p.footSeq = ft.seq; p.foot = ft.s; p.footOn = ft.s.flags & FF_ON; p.footHeard = t;
    } else if (h.type == C_MINIS && len >= (int)sizeof(Minis) && who >= 0 && h.id == who && who == host() && phase == ROAM) {   // the host's game: the mini Wardens
        Minis m; memcpy(&m, buf, sizeof m); P[who].lastHeard = t; if (m.n > MINIS) return;
        for (int k = 0; k < m.n; k++) { const float* f = &m.m[k].x; for (int i = 0; i < 7; i++) if (!std::isfinite(f[i])) return; }
        memcpy(M, m.m, sizeof M); nMinis = m.n;
    } else if (h.type == C_MINIHIT && len >= (int)sizeof(MiniHitMsg) && who >= 0 && h.id == who && phase == ROAM) {   // somebody hit one: keep it to pass on to the host
        MiniHitMsg m; memcpy(&m, buf, sizeof m); P[who].lastHeard = t;
        for (int k = HITS - 1; k > 0; k--) H[k] = H[k - 1]; H[0] = m.hit; H[0].by = (uint8_t)who; H[0].seq = ++hitSeq; if (!hitSeq) H[0].seq = hitSeq = 1;
    } else if (h.type == C_FOOT && len >= (int)sizeof(Foot) && who >= 0 && h.id == who && phase == SHOWDOWN) {
        Foot ft; memcpy(&ft, buf, sizeof ft); int k = slotOf(who); P[who].lastHeard = t; if (k < 0) return;
        if (S[k].heard && ft.seq < S[k].seq && S[k].seq - ft.seq < 100000) return;
        const float* f = &ft.s.x; for (int i = 0; i < 6; i++) if (!std::isfinite(f[i])) return;
        S[k].seq = ft.seq; S[k].s = ft.s; S[k].heard = true;
    } else if (h.type == C_SDSETUP && len >= (int)sizeof(SdSetup) && who >= 0 && h.id == who && phase == SHOWDOWN) {   // the winner's game says where the pick-ups lie (once)
        SdSetup su; memcpy(&su, buf, sizeof su); P[who].lastHeard = t;
        bool chooser = slotOf(who) == 0 || (S[0].player >= 0 && P[S[0].player].bot && who == host());   // the winner's game, or the host's if a bot won
        if (!chooser || sdDrops > 0 || sdStage == SD_LIVE || sdStage == SD_OVER || su.n > SD_DROPS) return;
        for (int i = 0; i < su.n; i++) { if (!std::isfinite(su.d[i].x) || !std::isfinite(su.d[i].y) || !std::isfinite(su.d[i].z)) return; }
        if (sdSiteKind == SITE_UNKNOWN) { for (int k = 0; k < 3; k++) if (!std::isfinite(su.site[k])) return; memcpy(sdSite, su.site, sizeof sdSite); sdSiteKind = SITE_POINT; }
        for (int i = 0; i < su.n; i++) { D[i] = su.d[i]; D[i].owner = NOBODY; } sdDrops = su.n;
    } else if (h.type == C_LEAVE && who >= 0) drop(who, "quit");
}

// the current custom track's file, a piece at a time, to every game that has not got it yet
static void sendTrackPieces() {
    if (track < TRACKS || track >= nTracks()) return; const CustomTrack& c = CT[track - TRACKS]; int n = (int)((c.text.size() + CHUNK - 1) / CHUNK);
    for (int i = 0; i < MAXP; i++) { Player& p = P[i]; if (!p.used || p.bot || p.have == track) continue;
        int k = p.chunkNext++ % n; TrackChunk m; memset(&m, 0, sizeof m); m.h = header(S_TRACK, 0xFF); m.track = (uint8_t)track; m.chunk = (uint8_t)k; m.nchunks = (uint8_t)n;
        m.len = (uint16_t)std::min((int)c.text.size() - k * CHUNK, CHUNK); m.total = (uint16_t)c.text.size(); m.crc = c.crc; memcpy(m.data, c.text.data() + k * CHUNK, m.len);
        sendTo(sock, p.addr, &m, (int)(sizeof m - CHUNK + m.len)); }
}
static void sendEventPieces(uint32_t tick) {   // twice a second a piece each (a file is a few pieces): games that join late get it too
    if (tick % 10 != 0) return; auto it = EV.find(track); if (it == EV.end()) return; const EvFile& e = it->second; int n = (int)((e.text.size() + CHUNK - 1) / CHUNK);
    for (int i = 0; i < MAXP; i++) { Player& p = P[i]; if (!p.used || p.bot) continue;
        int k = p.evNext++ % n; TrackChunk m; memset(&m, 0, sizeof m); m.h = header(S_EVENTS, 0xFF); m.track = (uint8_t)track; m.chunk = (uint8_t)k; m.nchunks = (uint8_t)n;
        m.len = (uint16_t)std::min((int)e.text.size() - k * CHUNK, CHUNK); m.total = (uint16_t)e.text.size(); m.crc = e.crc; memcpy(m.data, e.text.data() + k * CHUNK, m.len);
        sendTo(sock, p.addr, &m, (int)(sizeof m - CHUNK + m.len)); }
}
static void sendVote() {
    Vote m; memset(&m, 0, sizeof m); m.h = header(S_VOTE, 0xFF); m.track = (uint8_t)vote.track; m.by = (uint8_t)std::max(0, vote.by); m.open = vote.open; m.passed = vote.passed; m.left = (float)vote.left;
    for (int i = 0; i < MAXP; i++) if (P[i].used && !P[i].bot) { m.voters++; if (vote.ans[i] == 1) m.yes++; if (vote.ans[i] == 2) m.no++; }
    snprintf(m.name, sizeof m.name, "%s", vote.track >= TRACKS && vote.track < nTracks() ? CT[vote.track - TRACKS].name.c_str() : "");
    if (vote.track >= TRACKS && vote.track < nTracks()) {   // the road's points from the file's "road" lines, for the games' preview map
        const std::string& tx = CT[vote.track - TRACKS].text; size_t pos = 0; std::vector<float> v;
        while ((pos = tx.find("road", pos)) != std::string::npos) { if (pos == 0 || tx[pos - 1] == '\n') { const char* c = tx.c_str() + pos + 4; char* e = nullptr; while (true) { float f = strtof(c, &e); if (e == c) break; v.push_back(f); c = e; } } pos += 4; }
        int np = std::min((int)v.size() / 2, 60); m.npts = (uint8_t)np; for (int k = 0; k < np * 2; k++) m.pts[k] = (int16_t)std::max(-32000.0f, std::min(32000.0f, v[k]));
    }
    for (int i = 0; i < MAXP; i++) if (P[i].used && !P[i].bot) sendTo(sock, P[i].addr, &m, sizeof m);
}
// the shared-track vote, once a frame: opens in the lobby when a track is waiting, closes when everyone has answered or time is up
static void stepVote(double dt, double t) {
    if (!vote.open && pendTrack >= 0 && phase == LOBBY) {
        if (pendBy < 0 || !P[pendBy].used) { pendTrack = -1; return; }   // the sharer has gone
        vote.open = true; vote.passed = false; vote.track = pendTrack; vote.by = pendBy; vote.left = VOTE_TIME; memset(vote.ans, 0, sizeof vote.ans); vote.ans[pendBy] = 1;
        snprintf(vote.byName, sizeof vote.byName, "%s", P[pendBy].name); pendTrack = pendBy = -1; readySince = -1; for (auto& q : P) q.ready = false;
    }
    if (!vote.open) return;
    vote.left -= dt; int yes = 0, no = 0, people = 0, answered = 0;
    for (int i = 0; i < MAXP; i++) if (P[i].used && !P[i].bot) { people++; if (vote.ans[i]) answered++; if (vote.ans[i] == 1) yes++; if (vote.ans[i] == 2) no++; }
    if (phase != LOBBY || vote.left <= 0 || answered >= people) {
        vote.open = false; vote.passed = phase == LOBBY && yes > no; vote.closedT = t;
        say("vote on %s's track: %d yes, %d no: %s", vote.byName, yes, no, vote.passed ? "playing it" : "staying");
        if (vote.passed) { if (returnTrack < 0) returnTrack = track; track = vote.track; setPhase(LOBBY, -1); }
    }
}
static void sendRoam(uint32_t tick) {
    Roam m; memset(&m, 0, sizeof m); m.h = header(S_ROAM, 0xFF); m.tick = tick; int n = 0; double t = now();
    for (int i = 0; i < MAXP; i++) if (P[i].used && !P[i].bot && t - P[i].footHeard < 2) { RoamFoot& f = m.f[n++]; f.id = (uint8_t)i; f.on = P[i].footOn; f.s = P[i].foot; }
    m.nfeet = (uint8_t)n;
    if (phase == ROAM) { m.nminis = (uint8_t)nMinis; memcpy(m.m, M, sizeof M); m.nhits = HITS; memcpy(m.hits, H, sizeof H); }   // (the mini Wardens only on a roam server)
    for (int i = 0; i < MAXP; i++) if (P[i].used && !P[i].bot) sendTo(sock, P[i].addr, &m, sizeof m);
}
static void sendSnapshots(uint32_t tick) {
    Snapshot sn; memset(&sn, 0, sizeof sn); sn.h = header(S_SNAPSHOT, 0xFF); sn.tick = tick; sn.phase = phase; sn.track = (uint8_t)track; sn.laps = (uint8_t)laps; sn.weather = (uint8_t)(weather | (wxOver > 0 ? std::min(63, std::max(1, (int)lroundf(wxOver / 2))) : 0) << 2);   // (2.9.9.3: and the turn's length)
    sn.phaseT = (float)(phase == RACE ? raceT : phase == SHOWDOWN ? sdT : phaseT);
    int idx[MAXP], n = 0; for (int i = 0; i < MAXP; i++) if (P[i].used) idx[n++] = i;
    // places: finishers in order, then everyone still racing by distance covered, then spectators
    int order[MAXP]; for (int k = 0; k < n; k++) order[k] = idx[k];
    sortIdx(order, n, [](int a, int b) {
        if (P[a].racing != P[b].racing) return P[a].racing; if (P[a].finished != P[b].finished) return P[a].finished;
        if (P[a].finished) return P[a].finishOrder < P[b].finishOrder; if (P[a].s.progress != P[b].s.progress) return P[a].s.progress > P[b].s.progress; return a < b; });
    uint8_t place[MAXP] = {}; for (int k = 0; k < n; k++) place[order[k]] = (uint8_t)(k + 1);
    sn.count = (uint8_t)n; int hostNow = host();
    for (int k = 0; k < n; k++) {
        const Player& p = P[idx[k]]; PlayerSnap& o = sn.p[k]; o.id = (uint8_t)idx[k]; o.place = place[idx[k]]; memcpy(o.name, p.name, NAMELEN); o.s = p.s;
        o.s.flags = (p.s.flags & (F_BRAKING | F_DEAD | F_NITRO)) | (p.ready ? F_READY : 0) | (p.finished ? F_FINISHED : 0) | (p.racing ? F_RACING : 0) | (p.bot ? F_BOT : 0) | (idx[k] == hostNow ? F_HOST : 0); o.s.finishT = (float)p.finishT;
    }
    int bytes = (int)(sizeof(Snapshot) - sizeof(PlayerSnap) * (MAXP - n));
    for (int k = 0; k < n; k++) if (!P[idx[k]].bot) sendTo(sock, P[idx[k]].addr, &sn, bytes);
}

#define FCF_ONE_SERVER
#include "brserver.cpp"   // 5.0 the battle royale and domination: --royale or --domination runs that server instead
#undef FCF_ONE_SERVER

#ifdef FCF_IN_GAME
static void fresh() {   // a server started again in the same program: everything as it was at the start
    for (Player& p : P) p = Player(); track = 0; laps = 3; weather = wxMode = finishCount = 0; phase = LOBBY; phaseT = -1; raceT = 0; firstFinish = readySince = -1; cfgCountdown = 5; cfgResults = 12; cfgLobby = 0; cfgFinish = 45; cfgTimeout = 5; cfgSite = -1; cfgBots = BOTS; sdHost = -1; quiet = fixedTrack = false; cfgShowdown = true;
    CT.clear(); EV.clear(); for (Upload& u : UP) u = Upload(); cfgUploads = true; vote.open = vote.passed = false; vote.track = vote.by = -1; vote.left = 0; vote.closedT = -9; memset(vote.ans, 0, sizeof vote.ans); vote.byName[0] = 0; pendTrack = pendBy = returnTrack = -1; spaceT = -1; spaceEnd = -99; spaceRace = false;
    cfgRoam = false; cfgRoamMinutes = roamT = 0; nMinis = 0; hitSeq = 0; memset(M, 0, sizeof M); memset(H, 0, sizeof H); for (Slot& s : S) s = Slot(); sdStage = SD_DRIVE; sdT = 0; sdRing = SD_RING0; memset(Dback, 0, sizeof Dback); memset(sdSite, 0, sizeof sdSite); sdSiteKind = SITE_UNKNOWN; sdFighters = sdDrops = 0; sdWinner = -1; memset(D, 0, sizeof D);
    wxLines.clear(); wxEvs.clear(); wxTrack = -1; cfgWeather = 0; wxOver = 0; wxScripted = false; for (bool& b : wxPOk) b = false; cfgRate = 150; cfgShareGap = 120; cfgMinLap = 12; cfgPerIp = 4; cfgSharedMax = 200; perIpLoopback = false; dropped = 0; rateAddr.clear(); rateIp.clear(); lastShare.clear();
}
static int run(int argc, char** argv) {
#else
int main(int argc, char** argv) {
#endif
    for (int i = 1; i < argc; i++) { std::string a = argv[i]; if (a == "--royale" || a == "--domination") return brs::run(argc, argv); }   // (5.0 one server for every mode)
    int port = DEFPORT, trackArg = 0; const char* tracksDir = nullptr; const char* eventsDir = nullptr; bool customOnly = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i]; auto next = [&] { return i + 1 < argc ? argv[++i] : (char*)"0"; };
        if (a == "--port") port = atoi(next()); else if (a == "--laps") laps = std::max(1, std::min(20, atoi(next()))); else if (a == "--track") trackArg = atoi(next()); else if (a == "--tracks") tracksDir = next(); else if (a == "--events") eventsDir = next(); else if (a == "--custom-only") customOnly = true;
        else if (a == "--roam") cfgRoam = true;
        else if (a == "--no-uploads") cfgUploads = false;
        else if (a == "--rate") cfgRate = std::max(10.0, atof(next()));
        else if (a == "--per-ip") {
            cfgPerIp = std::max(1, atoi(next()));
            perIpLoopback = true;
        } else if (a == "--share-gap") cfgShareGap = std::max(0.0, atof(next()));
        else if (a == "--shared-max") cfgSharedMax = std::max(1, atoi(next()));
        else if (a == "--min-lap") cfgMinLap = std::max(0.0, atof(next()));
        else if (a == "--roam-minutes") cfgRoamMinutes = atof(next());
        else if (a == "--weather") { const char* v = next(); if (!strcmp(v, "random")) { wxMode = 1; weather = 1; } else weather = ((atoi(v) % 4) + 4) % 4; cfgWeather = weather; }
        else if (a == "--name") { snprintf(serverName, sizeof serverName, "%s", next()); for (char* c = serverName; *c; c++) *c = (char)toupper((unsigned char)*c); }
        else if (a == "--fixed-track") fixedTrack = true; else if (a == "--countdown") cfgCountdown = atof(next()); else if (a == "--results") cfgResults = atof(next());
        else if (a == "--lobby") cfgLobby = atof(next());
        else if (a == "--finish-timeout") cfgFinish = atof(next());
        else if (a == "--timeout") cfgTimeout = atof(next());
        else if (a == "--quiet") quiet = true;
        else if (a == "--no-showdown") cfgShowdown = false;
        else if (a == "--bots") cfgBots = std::max(0, std::min((int)BOTS, atoi(next())));
        else if (a == "--showdown-site") cfgSite = std::max(0.0, std::min(0.99, atof(next())));
        else {
            printf("fogcityfury-server [--port %d] [--laps 3] [--track 0-%d] [--fixed-track] [--countdown 5] [--results 12]\n"
                   "                   [--weather 0-3|random] [--lobby SECONDS] [--finish-timeout 45] [--timeout 5] [--quiet]\n"
                   "  --weather N        0 clear, 1 rain, 2 fog, 3 storm; 'random' picks a new one for each race\n"
                   "  --name NAME        what this server is called in the game's server list\n"
                   "  --royale           a battle royale server (domination by vote, the gauntlet); --domination: start on domination\n"
                   "                     (with them: --fixedmode no voting the mode, --nogauntlet, --players N, --nobots; --royale --help)\n"
                   "  --lobby S          start S seconds after the first player is ready (default 0: wait until everyone is ready)\n"
                   "  --finish-timeout S end the race S seconds after the winner finishes\n"
                   "  --fixed-track      stay on the same track instead of rotating\n"
                   "  --bots N           computer-driven cars added to each race, 0-4 (default 4; fewer if the server is full). One player's game drives them\n"
                   "  --no-showdown      end at the race results (by default the top three finishers then fight it out on foot)\n"
                   "  --showdown-site U  always put the showdown's ring that far round the lap (0-1) instead of somewhere new each race\n"
                   "  --tracks DIR       also rotate through the custom tracks (.fcft files) in DIR (track ids %d and up); players' games are sent them\n"
                   "  --custom-only      only the custom tracks from --tracks\n"
                   "  --no-uploads       players may not share tracks of their own from the lobby\n"
                   "  --share-gap S      seconds between tracks shared from one address (default 120)\n"
                   "  --shared-max N     shared tracks kept; then the oldest not in use is dropped (default 200)\n"
                   "  --per-ip N         players from one IP address (default 4; 127.x is exempt unless this is given)\n"
                   "  --rate N           packets a second one address may send before the rest are dropped (default 150)\n"
                   "  --min-lap S        a finish faster than S seconds a lap is not believed (default 12)\n"
                   "  --roam             a roam server: no laps, everyone drives and walks the island together (mini Wardens included)\n"
                   "  --events DIR       event files (trackN.fcfe, <custom name>.fcfe) to send the games (default: events/ if there)\n"
                   "  --roam-minutes M   roam: move on to the next track every M minutes (default: stay)\n", DEFPORT, TRACKS - 1, TRACKS);
            return a == "--help" ? 0 : 2;
        }
    }
    if (tracksDir) { loadTracks(tracksDir); printf("%d custom track(s) from %s\n", (int)CT.size(), tracksDir); for (size_t k = 0; k < CT.size(); k++) printf("  %d: %s\n", TRACKS + (int)k, CT[k].name.c_str()); }
#ifndef _WIN32
    { DIR* dp = eventsDir ? nullptr : opendir("events"); if (dp) { closedir(dp); eventsDir = "events"; } }
#else
    if (!eventsDir) { FILE* f = fopen("events/track0.fcfe", "rb"); if (f) { fclose(f); eventsDir = "events"; } }
#endif
    if (eventsDir || tracksDir) { printf("event files from %s\n", eventsDir ? eventsDir : tracksDir); loadEvents(eventsDir, tracksDir); }
    if (customOnly && CT.empty()) { fprintf(stderr, "--custom-only: no custom tracks\n"); return 2; }
    track = ((trackArg % nTracks()) + nTracks()) % nTracks(); if (customOnly && track < TRACKS) track = TRACKS;   // (no shared tracks yet: all of these are in the rotation)
    sock = openUdp(port); if (sock < 0) { fprintf(stderr, "cannot bind UDP port %d\n", port); return 1; }
#ifdef FCF_IN_GAME
    if (inGameUp) inGameUp(1);
#else
    signal(SIGINT, [](int) { running = false; }); signal(SIGTERM, [](int) { running = false; });
#endif
    say("Fog City Fury server: UDP port %d, protocol %d, %d laps, up to %d players", port, PROTO, laps, MAXP);
#ifndef FCF_IN_GAME
    srand((unsigned)time(nullptr));   // (in the game the dice are the game's)
#endif
    setPhase(cfgRoam ? ROAM : LOBBY, -1);
    double last = now(), lastSnap = 0; uint32_t tick = 0;
    while (running) {
        double t = now(), dt = t - last; last = t;
        uint8_t buf[2048]; sockaddr_in from;
        for (int guard = 0; guard < 500; guard++) { int n = recvFrom(sock, buf, sizeof buf, from); if (n <= 0) break;
            uint64_t ip = from.sin_addr.s_addr; if (!allow(rateAddr, ip << 16 | ntohs(from.sin_port), cfgRate, t) || !allow(rateIp, ip, cfgRate * 4, t)) { dropped++; continue; }   // flood control
            handle(buf, n, from, t); }
        { static double lastNote = 0; static long noted = 0; if (dropped != noted && t - lastNote > 10) { say("flood control: %ld packets dropped", dropped - noted); noted = dropped; lastNote = t; } }
        for (int i = 0; i < MAXP; i++) if (P[i].used && !P[i].bot && t - P[i].lastHeard > (t - P[i].loadNote < LOAD_GRACE ? LOAD_GRACE : cfgTimeout)) drop(i, "timed out");   // (building a track: more time)
        int n = count(), ready = 0, racing = 0, done = 0;
        int people = 0;   // people still in the race: when the last one leaves, it is over, bots or no bots
        for (auto& p : P) if (p.used) { if (p.ready && !p.bot) ready++; if (p.racing) { racing++; if (!p.bot) people++; if (p.finished) done++; } }
        switch (phase) {
        case LOBBY:
            if (ready > 0 && readySince < 0) readySince = t; if (ready == 0) readySince = -1;
            phaseT = (cfgLobby > 0 && readySince >= 0) ? std::max(0.0, cfgLobby - (t - readySince)) : -1;
            if (!vote.open && n > 0 && (ready == n || (cfgLobby > 0 && readySince >= 0 && t - readySince >= cfgLobby))) setPhase(COUNTDOWN, cfgCountdown);   // (not while the lobby votes on a shared track)
            break;
        case COUNTDOWN: phaseT -= dt; if (people == 0) backToRest(); else if (phaseT <= 0) setPhase(RACE, 0); break;
        case RACE:
            raceT += dt; wxStep();
            if (people == 0) backToRest();
            else if (done == racing || (cfgShowdown && !spaceRace && done >= SD_FIGHT) || (firstFinish >= 0 && raceT - firstFinish > cfgFinish) || raceT > 1200) { if (spaceRace || !startShowdown()) setPhase(RESULTS, cfgResults); }   // (with a showdown, the podium ends the race)
            break;
        case SHOWDOWN: if (people == 0) backToRest(); else stepShowdown(dt); break;
        case ROAM:   // nothing to finish; with --roam-minutes, on to the next track now and then
            roamT += dt; for (auto& p : P) if (p.used) p.racing = true;
            if (spaceT >= 0) {   // someone is under the golden UFO: the countdown goes out as the phase's time; then to space
                spaceT -= dt; phaseT = std::max(0.0, spaceT);
                if (n == 0) { spaceT = -1; phaseT = -1; }
                else if (spaceT <= 0) { spaceT = -1; returnTrack = track; track = SPACE; spaceRace = true; setPhase(COUNTDOWN, cfgCountdown); }
                break;
            }
            if (cfgRoamMinutes > 0 && roamT > cfgRoamMinutes * 60) { if (!fixedTrack) track = nextTrack(track, customOnly); setPhase(ROAM, -1); }
            break;
        case RESULTS:
            phaseT -= dt;
            if (phaseT <= 0 && spaceRace) backToRest();
            else if (phaseT <= 0) {
                if (returnTrack >= 0) {
                    track = returnTrack;
                    returnTrack = -1;
                } else if (!fixedTrack) track = nextTrack(track, customOnly);
                if (wxMode) weather = (int)(now() * 977) % 4;
                setPhase(LOBBY, -1);
            }
            break;
        }
        stepVote(dt, t);
        if (t - lastSnap >= 0.05) { lastSnap = t; sendSnapshots(tick++); if (phase == SHOWDOWN) sendShowdown(tick); sendTrackPieces(); sendEventPieces(tick); if ((phase == ROAM || phase == RACE || phase == RESULTS) && tick % 4 != 0) sendRoam(tick); if (tick % 5 == 0 && (vote.open || t - vote.closedT < 1.5)) sendVote(); }   // (roam: 15 times a second)
        sleepMs(4);
    }
    say("shutting down"); closeSock(sock); return 0;
}
#ifdef FCF_IN_GAME
static int runInGame(int argc, char** argv, void (*up)(int)) { fresh(); brs::fresh(); inGameUp = up; return run(argc, argv); }   // (on the thread; back when stopped)
static void stopInGame() { running = false; brs::running = false; }
static void readyInGame() { running = true; brs::running = true; }   // (before the thread starts)
}}   // namespace net::server
#endif
