// campaign.h - 3.6.10.40 the campaign: take Fog City back from the Wardens, district by district.
// Part of game.cpp, which includes it after career.h: one translation unit, so this uses whatever is declared above it.
//
// ENTER on the title opens the district map (the CAMPMAP state). Six districts, each a track, then the finale on the
// Space Ring. A district has three events, each opened by the one before it:
//   1. RACE      finish in the top three
//   2. ROAM      take down six mini Wardens in free roam (minis.h); done, the portal opens (portal.h): through it, the map
//   3. RAMPAGE   the race with guns, then win the showdown on foot (on the water, where there is no showdown: win the race)
// Taking a district (its third event) opens the next; all six open the finale, a race on the Space Ring to win. The
// map's last row is FREE PLAY: the old menus (the car, the track, every mode). Progress is saved in
// fogcityfury.campaign next to the save (not on the 360, which keeps no files).
#pragma once
namespace camp {
static const int ND = 7, NE = 3, FINALE = 6;
struct District { const char* name; const char* blurb; int builtIn; const char* file; };   // builtIn: a track number; else file (a bundled track's, -1); -2: the Space Ring
static const District DS[ND] = {
    { "HILLTOP HEIGHTS", "WHERE THE WARDENS FIRST TOOK THE STREETS",  0, "" },
    { "BAYSIDE BREAKER", "THE CAUSEWAY AND THE BAY",                  1, "" },
    { "MIDNIGHT MILE",   "THE CITY AFTER DARK",                       3, "" },
    { "DUST BOWL",       "OUT IN THE DESERT, SOMETHING STIRS",       -1, "dust-bowl" },
    { "FROSTBITE",       "THE FROZEN NORTH",                         -1, "frostbite" },
    { "MARINE MAYHEM",   "THE WATER: JETSKIS ONLY",                  -1, "marine-mayhem" },
    { "SPACE RING",      "THE WARDENS' LAST STAND",                  -2, "" } };
static int KILLS = 6;   // the roam event: mini Wardens to take down (--campkills N: tests)

static bool on = false;                 // on the map, or in an event from it
static int done[ND] = {};               // each district's events done (bit e)
static int sel = 0, row = 0;            // the district picked on the map; its event row (NE: FREE PLAY)
static int curD = -1, curE = -1;        // the event going on
static bool recorded = false; static int killStart = 0; static float goalT = -1;
static int events = 0, taken = 0;       // (tests) events done, districts taken this run
static const char* msg = ""; static float msgT = -99;
// 5.0 a start and a finish: the story told on the map the first time (STORY_INTRO), and the ending once the finale is won
static int story = 0, page = 0; static bool seen = false, ended = false, endDue = false; static int kills = 0, lastK = -1; static bool newArmed = false;
enum { STORY_INTRO = 1, STORY_END = 2 };
static bool inStory() { return story != 0; }   // (settings.h: the touch buttons while it is shown)

static int trackOf(int d) {             // the district's track (-1: not installed)
    if (d < 0 || d >= ND) return -1; const District& D = DS[d];
    if (D.builtIn >= 0) return D.builtIn < (int)TRACKS.size() ? D.builtIn : -1;
    if (D.builtIn == -2) return spaceTrack();
    for (int t = NTRACKS; t < (int)TRACKS.size(); t++) {
        if (TRACKS[t].file.empty() || TRACKS[t].space) continue;   // (hidden ones too: the copies made below)
        std::string n = TRACKS[t].file; size_t sl = n.find_last_of("/\\"); if (sl != std::string::npos) n = n.substr(sl + 1);
        size_t dot = n.rfind('.'); if (dot != std::string::npos) n = n.substr(0, dot);
        if (n == D.file) return t;
    }
    for (const BundledTrack& b : BUNDLED)   // (not in your tracks folder, deleted or never put there: the game's own copy)
        if (std::string(b.file) == std::string(D.file) + ".fcft") { TrackDef d; if (trackParse(b.text, d, TRACKS[0])) { d.file = b.file; d.deleted = true; return trackAdd(d); } }
    return -1;
}
static bool water(int d) { int t = trackOf(d); return t >= 0 && TRACKS[t].water; }
static int nEvents(int d) { return d == FINALE ? 1 : NE; }
static bool isTaken(int d) { return (done[d] >> (nEvents(d) - 1)) & 1; }
static bool unlocked(int d) {
    if (d == 0) return true;
    if (d == FINALE) { for (int k = 0; k < FINALE; k++) if (!isTaken(k)) return false; return true; }
    return isTaken(d - 1);
}
static bool evOpen(int d, int e) { return unlocked(d) && e < nEvents(d) && (e == 0 || ((done[d] >> (e - 1)) & 1)); }
static int nTaken() { int n = 0; for (int d = 0; d < FINALE; d++) n += isTaken(d); return n; }
static bool won() { return isTaken(FINALE); }
static const char* evName(int d, int e) {
    if (d == FINALE) return "THE FINAL RACE: WIN IT";
    if (e == 0) return "RACE: FINISH IN THE TOP THREE";
    if (e == 1) return "ROAM: TAKE DOWN SIX WARDENS";
    return water(d) ? "RAMPAGE: WIN THE RACE" : "RAMPAGE: WIN THE SHOWDOWN";
}

static std::string path() { std::string p = savePath(); return p.substr(0, p.size() - 3) + "campaign"; }
static void load() {
#ifndef FCF_GFX_XSDK
    if (noSave) return; FILE* f = fopen(path().c_str(), "r"); if (!f) return; int d, m; char w[24];
    while (fscanf(f, "%23s", w) == 1) {
        if (!strcmp(w, "district")) { if (fscanf(f, "%d %d", &d, &m) != 2) break; if (d >= 0 && d < ND) done[d] = m & 7; }
        else if (!strcmp(w, "story")) { int a, b; if (fscanf(f, "%d %d", &a, &b) != 2) break; seen = a; ended = b; }
        else if (!strcmp(w, "wardens")) { if (fscanf(f, "%d", &kills) != 1) break; }
        else break;
    }
    fclose(f);
#endif
}
static void save() {
#ifndef FCF_GFX_XSDK
    if (noSave) return; FILE* f = fopen(path().c_str(), "w"); if (!f) return;
    for (int d = 0; d < ND; d++) fprintf(f, "district %d %d\n", d, done[d]);
    fprintf(f, "story %d %d\nwardens %d\n", (int)seen, (int)ended, kills);
    fclose(f);
#endif
}
static bool noLoad = false;   // (--campdone: tests set the progress)
static void loadOnce() { static bool loaded = false; if (!loaded) { loaded = true; if (!noLoad) load(); } }

// what the city remembers of each district (city.h's files, read when the map opens or the story turns a page, not every frame)
static int mem[ND][5] = {};
static void readMem() { for (int d = 0; d < ND; d++) { int t = trackOf(d); if (t >= 0) city::tally(t, mem[d]); else for (int i = 0; i < 5; i++) mem[d][i] = 0; } }
static void show(int d) {   // the district behind the map: its track, built in the background as the track screen does
    int t = trackOf(d); if (t < 0 || t == W.id) return; selTrack = t; pendingTrack = t; pendingT = 0.2f;
}
static int progress() { int n = 0; for (int d = 0; d < ND; d++) n += done[d] != 0; return n; }
static void open(bool fromTitle = false) {   // the map: from the title, or back from an event
    loadOnce(); newArmed = false;
    if (fromTitle && !seen && !progress()) { story = STORY_INTRO; page = 0; }   // (a new game: the story first)
    if (endDue) { endDue = false; story = STORY_END; page = 0; }   // (the finale won: the ending)
    on = true; curD = curE = -1; goalT = -1; footReset(); showdownOn = false; exploreMode = rampage = trialMode = false; champOn = false; sayClear();
    if (!unlocked(sel)) sel = 0;
    for (int d = 0; d < ND; d++) if (unlocked(d) && !isTaken(d)) sel = d;   // (the furthest district still to take)
    row = 0; for (int e = 0; e < nEvents(sel); e++) if (evOpen(sel, e) && !((done[sel] >> e) & 1)) { row = e; break; }
    state = CAMPMAP; setupCars(false); show(sel); readMem();
}
static void leave() { on = false; curD = curE = -1; state = TITLE; setupCars(false); }
static void freePlay() { on = false; curD = curE = -1; selMode = 0; exploreMode = false; state = CARSEL; setupCars(false); }

static void start(int d, int e) {   // an event: its track, its mode, three laps
    int t = trackOf(d); if (t < 0 || !evOpen(d, e)) return;
    on = true; curD = d; curE = e; recorded = false; goalT = -1;
    selMode = d == FINALE ? 0 : e == 0 ? 0 : e == 1 ? 1 : 2; selLaps = 3; selWeather = TRACKS[t].wx; weather = selWeather;
    pendingTrack = -1; if (W.id != t || W.preview) loadTrack(t);
    startRace(); killStart = mini::killed + jetdrop::downed;   // (3.6.10.48 every Warden counts)
    char b[96]; snprintf(b, sizeof b, "%s  -  %s", DS[d].name, evName(d, e)); say(b, SAY_INFO, 5);
}
static void complete(const char* m) {
    bool was = isTaken(curD); done[curD] |= 1 << curE; events++; save();
    if (!was && isTaken(curD)) { taken++; msg = curD == FINALE ? "FOG CITY IS FREE" : "DISTRICT TAKEN"; if (curD == FINALE) { endDue = true; ended = true; save(); } } else msg = m;
    msgT = T; say(msg, SAY_GOOD, 4);
    if (isTaken(curD) && curD < FINALE) { int n = curD + 1 < FINALE && unlocked(curD + 1) ? curD + 1 : unlocked(FINALE) ? FINALE : -1;
        if (n >= 0) { char b[80]; snprintf(b, sizeof b, "%s IS OPEN", DS[n].name); say(b, SAY_COOL, 4); } }
}
static void step(float dt) {   // each frame (update.h)
    if (!on || curD < 0) return;
    { int k = mini::killed + jetdrop::downed; if (lastK >= 0 && k > lastK) kills += k - lastK; lastK = k; }   // (every Warden of the campaign, for the ending)
    if (curE == 1 && curD != FINALE && state == RACE && exploreMode) {   // the roam event: six Wardens down (3.6.10.46: then the portal opens, and through it, the map)
        if (goalT < 0 && mini::killed + jetdrop::downed - killStart >= KILLS) { goalT = 0; complete("WARDENS DOWN"); }
        return;
    }
    if (state == RESULTS && !recorded) {   // a race over: did it do what the event asks?
        recorded = true; bool ok = false;
        if (curD == FINALE || (curE == 2 && water(curD))) ok = !timeUp && finalPlace == 1;
        else if (curE == 0) ok = !timeUp && finalPlace >= 1 && finalPlace <= 3;
        else if (curE == 2) ok = shdResult && fighters[0].place == 1;
        if (ok) complete("EVENT DONE"); else { msg = curE == 2 && !water(curD) && curD != FINALE ? "THE WARDENS HOLD ON - TRY AGAIN" : "NOT THIS TIME - TRY AGAIN"; msgT = T; }
    }
}
static bool backFromResults() { if (!on || curD < 0) return false; open(); return true; }   // (input.h: ENTER or ESC on the results)
static bool backFromPause() { if (!on || curD < 0) return false; open(); return true; }     // (input.h: Q in the pause menu)

static int storyPages() { return story == STORY_INTRO ? 3 : 3; }
static void newGame() {   // every district back to the Wardens, and the city forgets you
    for (int d = 0; d < ND; d++) { done[d] = 0; int t = trackOf(d); if (t >= 0) city::wipe(t); }
    seen = ended = false; kills = 0; save(); readMem(); sel = 0; row = 0; show(0); story = STORY_INTRO; page = 0; msg = "A NEW GAME"; msgT = T;
}
static void key(SDL_Keycode k) {
    auto blip = [] { tone(700, 0.08f, 0.3f, 2); };
    if (story) {   // the story: ENTER on, ESC past it
        if (k == SDLK_RETURN || k == SDLK_SPACE) { blip(); if (++page >= storyPages()) { if (story == STORY_INTRO) seen = true; story = 0; save(); } }
        else if (k == SDLK_ESCAPE) { blip(); if (story == STORY_INTRO) seen = true; story = 0; save(); }
        return;
    }
    const bool hasNew = progress() > 0;   // (a NEW GAME row, below FREE PLAY, once there is something to start over from)
    const int rows = nEvents(sel) + 1 + hasNew;   // (then FREE PLAY)
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
        int d = sel, s = k == SDLK_RIGHT ? 1 : -1;
        for (int i = 0; i < ND; i++) { d = (d + s + ND) % ND; if (unlocked(d)) break; }
        if (d != sel) { sel = d; blip(); show(sel); row = 0; for (int e = 0; e < nEvents(sel); e++) if (!((done[sel] >> e) & 1)) { row = e; break; } }
    }
    else if (k == SDLK_UP) { row = (row + rows - 1) % rows; blip(); newArmed = false; }
    else if (k == SDLK_DOWN) { row = (row + 1) % rows; blip(); newArmed = false; }
    else if (k == SDLK_RETURN || k == SDLK_SPACE) {
        if (row == nEvents(sel) + 1) { if (!newArmed) { newArmed = true; msg = "ENTER AGAIN TO WIPE YOUR PROGRESS AND THE CITY'S MEMORY"; msgT = T; tone(300, 0.2f, 0.4f, 2); } else { tone(520, 0.12f, 0.4f, 2); newGame(); } return; }
        if (row >= nEvents(sel)) { tone(520, 0.12f, 0.4f, 2); freePlay(); }
        else if (trackOf(sel) < 0) { msg = "THIS DISTRICT'S TRACK IS MISSING"; msgT = T; tone(200, 0.3f, 0.4f, 2); }
        else if (evOpen(sel, row)) { tone(520, 0.12f, 0.4f, 2); tone(1040, 0.2f, 0.4f, 2, 0, 0.08f); start(sel, row); }
        else { msg = "FINISH THE EVENT ABOVE FIRST"; msgT = T; tone(200, 0.3f, 0.4f, 2); }
    }
    else if (k == SDLK_ESCAPE) { blip(); leave(); }
}

// ---- the story pages (the first time, and the ending)
struct Page { const char* title; const char* lines[5]; };
static const Page INTRO[3] = {
    { "FOG CITY", { "THE WARDENS CAME IN WITH THE FOG.", "ARMOURED DRONES ON EVERY CORNER. THE STREETS CLOSED.", "THE RACES OUTLAWED. THE CITY WENT QUIET.", "", "NOT EVERYONE STOPPED DRIVING." } },
    { "SIX DISTRICTS", { "TAKE THEM BACK ONE AT A TIME.", "WIN THEIR RACE. HUNT THEIR WARDENS. BEAT THEM ON FOOT.", "EACH DISTRICT YOU TAKE OPENS THE NEXT.", "", "THEN THE SPACE RING, WHERE THEY HOLD OUT. END IT THERE." } },
    { "THE CITY REMEMBERS", { "LAND A BIG JUMP AND IT BECOMES A LINE WITH YOUR NAME ON IT.", "PUT TWO ROCKETS INTO A BUILDING AND IT COMES DOWN, FOR GOOD.", "MAKE NOISE AND THE WARDENS COME. MAKE A NAME AND THE RIVALS DO.", "", "WHEN YOU ROAM, THE PANEL AT THE TOP SAYS WHAT TO DO NEXT." } } };
static void drawStory(float Wd, float Hd) {
    char b[160]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.6f, 0.63f, 0.7f), green(0.4f, 1, 0.55f);
    ui.rect(0, 0, Wd, Hd, V3(0, 0, 0), 0.78f);
    float y = Hd / 2 - 170; const int np = storyPages();
    if (story == STORY_INTRO) {
        const Page& P = INTRO[std::min(page, 2)]; ui.text(Wd / 2, y, 5, yel, P.title, 1, 1, 0.12f);
        for (int i = 0; i < 5; i++) ui.text(Wd / 2, y + 90 + i * 38, 2.5f, i == 4 ? white : V3(0.82f, 0.85f, 0.9f), P.lines[i], 1);
    } else if (page == 0) {
        ui.text(Wd / 2, y, 5.5f, green, "FOG CITY IS FREE", 1, 1, 0.12f);
        const char* L[5] = { "THE RING GOES DARK. THE LAST OF THE WARDENS FALL OUT OF THE SKY.", "THE FOG LIFTS OFF THE BAY FOR THE FIRST TIME IN YEARS.", "THE STREETS ARE OPEN AGAIN, AND EVERYONE KNOWS WHO OPENED THEM.", "", "YOU DID." };
        for (int i = 0; i < 5; i++) ui.text(Wd / 2, y + 96 + i * 38, 2.5f, i == 4 ? yel : V3(0.82f, 0.85f, 0.9f), L[i], 1);
    } else if (page == 1) {   // what the city remembers of you: every district's file, added up
        int sum[5] = {}; for (int d = 0; d < ND; d++) for (int i = 0; i < 5; i++) sum[i] += mem[d][i];
        int ev = 0; for (int d = 0; d < ND; d++) for (int e = 0; e < nEvents(d); e++) ev += (done[d] >> e) & 1;
        ui.text(Wd / 2, y, 4.2f, yel, "WHAT THE CITY REMEMBERS", 1, 1, 0.1f);
        struct R { const char* k; int v; } rows[6] = { { "EVENTS WON", ev }, { "WARDENS BROUGHT DOWN", kills }, { "LINES WITH YOUR NAME", sum[0] }, { "BUILDINGS LEFT IN RUBBLE", sum[2] }, { "RIVALS BEATEN", sum[3] }, { "YOUR NAME", sum[4] } };
        for (int i = 0; i < 6; i++) { float ry = y + 84 + i * 40; ui.text(Wd / 2 - 20, ry, 2.6f, V3(0.82f, 0.85f, 0.9f), rows[i].k, 2); snprintf(b, sizeof b, "%d", rows[i].v); ui.text(Wd / 2 + 20, ry, 2.6f, white, b); }
    } else {
        ui.text(Wd / 2, y + 40, 6, yel, "THE END", 1, 1, 0.14f);
        ui.text(Wd / 2, y + 140, 2.6f, white, "THANKS FOR PLAYING FOG CITY FURY.", 1);
        ui.text(Wd / 2, y + 190, 2.2f, dim, "THE MAP STAYS OPEN: PLAY ANY EVENT AGAIN, ROAM THE CITY, OR START A NEW GAME.", 1);
    }
    for (int i = 0; i < np; i++) ui.rect(Wd / 2 - np * 14 + i * 28 + 6, Hd - 110, 16, 6, i == page ? yel : dim, i == page ? 1 : 0.5f);
    if (!touchOn) ui.text(Wd / 2, Hd - 70, 2.3f, white, P("ENTER: ON     ESC: SKIP", "{A} ON     {B} SKIP"), 1);
}

static void draw(float Wd, float Hd) {
    if (story) { drawStory(Wd, Hd); return; }
    char b[160]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), org(1, 0.5f, 0.1f), dim(0.55f, 0.58f, 0.65f), green(0.4f, 1, 0.55f), red(1, 0.35f, 0.3f);
    ui.rect(0, 0, Wd, Hd, V3(0, 0, 0), 0.3f);
    ui.text(Wd / 2, 34, 5, yel, won() ? "FOG CITY IS FREE" : "TAKE BACK FOG CITY", 1, 1, 0.12f);
    snprintf(b, sizeof b, "%d OF 6 DISTRICTS TAKEN%s", nTaken(), won() ? "  -  THE WARDENS ARE BEATEN" : ""); ui.text(Wd / 2, 92, 2.4f, dim, b, 1);
    // the districts along the top, the picked one lit
    const float bw = std::min(170.0f, (Wd - 80) / ND), x0 = Wd / 2 - bw * ND / 2;
    for (int d = 0; d < ND; d++) {
        float x = x0 + d * bw; bool s = d == sel, u = unlocked(d), tk = isTaken(d);
        ui.rect(x + 4, 126, bw - 8, 70, s ? V3(0.10f, 0.32f, 0.55f) : V3(0.05f, 0.06f, 0.09f), s ? 0.92f : 0.72f);
        snprintf(b, sizeof b, "%d", d + 1); ui.text(x + bw / 2, 134, 2.6f, s ? yel : u ? white : dim, d == FINALE ? "FINALE" : b, 1);
        ui.text(x + bw / 2, 166, 1.9f, tk ? green : u ? (s ? white : V3(0.8f, 0.82f, 0.86f)) : dim, tk ? "TAKEN" : u ? "OPEN" : "LOCKED", 1);
        if (d < ND - 1) ui.rect(x + bw - 4, 159, 8, 4, isTaken(d) ? green : dim, 0.8f);
    }
    // the picked district: its name, what it is, its events
    const District& D = DS[sel]; float px = Wd / 2 - 430, py = 222;
    ui.rect(px, py, 860, 300, V3(0.02f, 0.03f, 0.06f), 0.78f);
    ui.text(px + 24, py + 16, 4.2f, unlocked(sel) ? white : dim, D.name);
    ui.text(px + 24, py + 62, 2.2f, V3(0.75f, 0.8f, 0.9f), unlocked(sel) ? D.blurb : "TAKE THE DISTRICT BEFORE IT TO OPEN THIS ONE");
    if (trackOf(sel) < 0) ui.text(px + 24, py + 88, 2.0f, red, "ITS TRACK IS MISSING FROM YOUR TRACKS FOLDER");
    const bool hasNew = progress() > 0; if (hasNew) ui.rect(px, py + 300, 860, 36, V3(0.02f, 0.03f, 0.06f), 0.78f);
    for (int e = 0; e <= nEvents(sel) + hasNew; e++) {
        float y = py + 112 + e * 44; bool s = e == row, fp = e == nEvents(sel);
        if (e == nEvents(sel) + 1) { ui.rect(px + 16, y, 828, 38, s ? V3(0.10f, 0.32f, 0.55f) : V3(0.05f, 0.06f, 0.09f), s ? 0.92f : 0.6f); ui.text(px + 40, y + 9, 2.5f, s ? (newArmed ? V3(1, 0.35f, 0.3f) : yel) : dim, newArmed ? "NEW GAME  -  ENTER AGAIN TO START OVER" : "NEW GAME  -  START THE STORY AGAIN"); continue; }
        ui.rect(px + 16, y, 828, 38, s ? V3(0.10f, 0.32f, 0.55f) : V3(0.05f, 0.06f, 0.09f), s ? 0.92f : 0.6f);
        if (fp) { ui.text(px + 40, y + 9, 2.5f, s ? yel : V3(0.5f, 0.9f, 1), "FREE PLAY  -  ANY CAR, ANY TRACK, ANY MODE"); continue; }
        bool dn = (done[sel] >> e) & 1, op = evOpen(sel, e);
        snprintf(b, sizeof b, "%d", e + 1); ui.text(px + 40, y + 9, 2.5f, s ? yel : dim, b, 1);
        ui.text(px + 66, y + 9, 2.5f, op ? (s ? white : V3(0.85f, 0.87f, 0.9f)) : dim, evName(sel, e));
        ui.text(px + 820, y + 9, 2.4f, dn ? green : op ? yel : dim, dn ? "DONE" : op ? "READY" : "LOCKED", 2);
    }
    if (T - msgT < 4) ui.text(Wd / 2, 562, 3.2f, org, msg, 1, clampf((4 - (T - msgT)) * 2, 0, 1));
    { const int* t5 = mem[sel]; if (unlocked(sel)) { if (t5[1] || t5[2]) { snprintf(b, sizeof b, "THE CITY REMEMBERS YOU HERE:  %d LINES (%d YOURS)   %d SCARS   %d RIVALS BEATEN", t5[1], t5[0], t5[2], t5[3]); ui.text(Wd / 2, py + 92, 2.0f, V3(1, 0.85f, 0.3f), b, 1); } } }
    snprintf(b, sizeof b, "YOUR CAR: %s", SPECS[selCar].name); ui.text(Wd / 2, 604, 2.2f, dim, b, 1);
    if (!touchOn) ui.text(Wd / 2, Hd - 56, 2.3f, white, P("LEFT / RIGHT: DISTRICT     UP / DOWN: EVENT     ENTER: GO     ESC: TITLE", "{DPAD} DISTRICT AND EVENT     {A} GO     {B} TITLE"), 1);
}
}   // namespace camp
