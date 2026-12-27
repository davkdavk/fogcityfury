// campaign.h - 3.6.10.40 the campaign: take Fog City back from the Wardens, district by district.
// Part of game.cpp, which includes it after career.h: one translation unit, so this uses whatever is declared above it.
//
// ENTER on the title opens the district map (the CAMPMAP state). Six districts, each a track, then the finale on the
// Space Ring. 5.0: a district is three races on its island's three courses (World::setCourse), each opened by the one
// before it:
//   1. ROAD      the main road: finish in the top three
//   2. GRAVEL    the gravel course across the island: finish in the top three
//   3. RALLY     the rally circuit, dirt and jumps: win it
// On the water (Marine Mayhem: no other courses) the second is a race in a storm (top two) and the third a race to win.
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
    if (water(d)) return e == 0 ? "RACE: FINISH IN THE TOP THREE" : e == 1 ? "STORM RACE: FINISH IN THE TOP TWO" : "THE BIG ONE: WIN IT";
    return e == 0 ? "ROAD: FINISH IN THE TOP THREE" : e == 1 ? "GRAVEL: FINISH IN THE TOP THREE" : "RALLY: WIN IT";
}
static int wins = 0, podiums = 0;   // (5.0 every campaign race: firsts, and top threes, for the ending)

static std::string path() { std::string p = savePath(); return p.substr(0, p.size() - 3) + "campaign"; }
static void load() {
    if (noSave) return; FILE* f = fopen(path().c_str(), "r"); if (!f) return; int d, m; char w[24];
    while (fscanf(f, "%23s", w) == 1) {
        if (!strcmp(w, "district")) { if (fscanf(f, "%d %d", &d, &m) != 2) break; if (d >= 0 && d < ND) done[d] = m & 7; }
        else if (!strcmp(w, "story")) { int a, b; if (fscanf(f, "%d %d", &a, &b) != 2) break; seen = a; ended = b; }
        else if (!strcmp(w, "wardens")) { if (fscanf(f, "%d", &kills) != 1) break; }
        else if (!strcmp(w, "results")) { if (fscanf(f, "%d %d", &wins, &podiums) != 2) break; }
        else break;
    }
    fclose(f);
}
static void save() {
    if (noSave) return; FILE* f = fopen(path().c_str(), "w"); if (!f) return;
    for (int d = 0; d < ND; d++) fprintf(f, "district %d %d\n", d, done[d]);
    fprintf(f, "story %d %d\nwardens %d\nresults %d %d\n", (int)seen, (int)ended, kills, wins, podiums);
    fclose(f);
}
static bool noLoad = false;   // (--campdone: tests set the progress)
static void loadOnce() { static bool loaded = false; if (!loaded) { loaded = true; if (!noLoad) load(); } }

static void show(int d) {   // the district behind the map: its track, built in the background as the track screen does
    int t = trackOf(d); if (t < 0 || t == W.id) return; selTrack = t; pendingTrack = t; pendingT = 0.2f;
}
static int progress() { int n = 0; for (int d = 0; d < ND; d++) n += done[d] != 0; return n; }
static void open(bool fromTitle = false) {   // the map: from the title, or back from an event
    loadOnce(); newArmed = false;
    if (fromTitle && !seen && !progress()) { story = STORY_INTRO; page = 0; }   // (a new game: the story first)
    if (endDue) { endDue = false; story = STORY_END; page = 0; }   // (the finale won: the ending)
    on = true; curD = curE = -1; goalT = -1; footReset(); showdownOn = false; exploreMode = rampage = trialMode = false; sayClear();
    if (!unlocked(sel)) sel = 0;
    for (int d = 0; d < ND; d++) if (unlocked(d) && !isTaken(d)) sel = d;   // (the furthest district still to take)
    row = 0; for (int e = 0; e < nEvents(sel); e++) if (evOpen(sel, e) && !((done[sel] >> e) & 1)) { row = e; break; }
    state = CAMPMAP; setupCars(false); show(sel);
}
static void leave() { save(); on = false; curD = curE = -1; state = TITLE; setupCars(false); }   // (5.0 kept as you leave the map)
static bool picking = false; static int pickD = 0, pickE = 0;
static void freePlay() { picking = false; on = false; curD = curE = -1; selMode = 0; exploreMode = false; state = CARSEL; setupCars(false); }

// 7.0.1 (the user: "cant select cars on races"): a race picked on the map asks which car first (it went straight off in whatever the garage had)
static void pickCar(int d, int e) { picking = true; pickD = d; pickE = e; state = CARSEL; setupCars(false); }
static void start(int d, int e) {   // an event: its track, its mode, three laps
    int t = trackOf(d); if (t < 0 || !evOpen(d, e)) return;
    on = true; curD = d; curE = e; recorded = false; goalT = -1;
    selMode = 0; selLaps = 3; selWeather = TRACKS[t].wx; selCourse = d == FINALE || water(d) ? 0 : e;   // (5.0 three races, on the island's three courses)
    pendingTrack = -1; if (W.id != t || W.preview) loadTrack(t);
    selWeather = water(d) && e == 1 ? 3 : TRACKS[t].wx; weather = selWeather;   // (after the track: loading it puts back its own weather. The water's second: a storm)
    startRace();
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
    if (state == RESULTS && !recorded) {   // a race over: did it do what the event asks?
        recorded = true; bool ok = false;
        const int need = curD == FINALE || curE == 2 ? 1 : curE == 1 && water(curD) ? 2 : 3;
        ok = !timeUp && finalPlace >= 1 && finalPlace <= need;
        if (!timeUp && finalPlace == 1) wins++; if (!timeUp && finalPlace >= 1 && finalPlace <= 3) podiums++;
        if (ok) complete("RACE WON BACK"); else { msg = "NOT THIS TIME - TRY AGAIN"; msgT = T; save(); }
    }
}
static bool backFromResults() { if (!on || curD < 0) return false; open(); return true; }   // (input.h: ENTER or ESC on the results)
static bool backFromPause() { if (!on || curD < 0) return false; open(); return true; }     // (input.h: Q in the pause menu)

static int storyPages() { return story == STORY_INTRO ? 3 : 3; }
static void newGame() {   // every district back to the Wardens, and the city forgets you
    for (int d = 0; d < ND; d++) done[d] = 0;
    seen = ended = false; kills = 0; wins = podiums = 0; save(); sel = 0; row = 0; show(0); story = STORY_INTRO; page = 0; msg = "A NEW GAME"; msgT = T;
}
// ---- 5.5.0 the garage (upgrades.h): the car you drive, its four parts and their stages; points to spend. UP / DOWN: a part,
// ENTER: its next stage, LEFT / RIGHT: another car, ESC: back to the map
static bool garage = false; static int gRow = 0;
static void garageKey(SDL_Keycode k) {
    auto blip = [] { tone(700, 0.08f, 0.3f, 2); };
    if (k == SDLK_UP) { gRow = (gRow + upg::NPART - 1) % upg::NPART; blip(); }
    else if (k == SDLK_DOWN) { gRow = (gRow + 1) % upg::NPART; blip(); }
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) { int c = selCar, s = k == SDLK_RIGHT ? 1 : -1; for (int i = 0; i < NCARS; i++) { c = (c + s + NCARS) % NCARS; if (carOpen(c)) break; } selCar = c; blip(); }
    else if (k == SDLK_RETURN || k == SDLK_SPACE) {
        const int l = upg::lv[selCar][gRow];
        if (l >= upg::MAXLV) { msg = "THAT PART IS AS GOOD AS IT GETS"; msgT = T; tone(300, 0.15f, 0.4f, 2); }
        else if (upg::buy(selCar, gRow)) { char b[96]; snprintf(b, sizeof b, "%s: %s FITTED", upg::PART_NAME[gRow], upg::STAGE[l + 1]); msg = ""; say(b, SAY_GOOD, 2); tone(660, 0.1f, 0.4f, 2); tone(990, 0.2f, 0.4f, 2, 0, 0.1f); msgT = -99; }
        else { msg = "NOT ENOUGH POINTS - WIN RACES IN THE CAMPAIGN"; msgT = T; tone(200, 0.3f, 0.4f, 2); }
    }
    else if (k == SDLK_ESCAPE) { blip(); garage = false; }
}
static void drawGarage(float Wd, float Hd) {
    char b[160]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.55f, 0.58f, 0.65f), green(0.4f, 1, 0.55f), org(1, 0.5f, 0.1f);
    const float px = Wd / 2 - 430, py = 222; ui.rect(px, py, 860, 340, V3(0.02f, 0.03f, 0.06f), 0.9f);
    snprintf(b, sizeof b, "GARAGE: %s", SPECS[selCar].name); ui.text(px + 24, py + 16, 4.2f, white, b);
    snprintf(b, sizeof b, "%d POINTS", upg::pts); ui.text(px + 836, py + 24, 3.2f, yel, b, 2);
    ui.text(px + 24, py + 62, 2.2f, V3(0.75f, 0.8f, 0.9f), "LATER DISTRICTS ARE FASTER: YOU WILL NEED THE PARTS");
    for (int p = 0; p < upg::NPART; p++) {
        const float y = py + 104 + p * 56; const bool s = p == gRow; const int l = upg::lv[selCar][p];
        ui.rect(px + 16, y, 828, 50, s ? V3(0.10f, 0.32f, 0.55f) : V3(0.05f, 0.06f, 0.09f), s ? 0.92f : 0.6f);
        ui.text(px + 34, y + 6, 2.6f, s ? yel : white, upg::PART_NAME[p]); ui.text(px + 34, y + 31, 1.8f, dim, upg::PART_DOES[p]);
        for (int k = 0; k < upg::MAXLV; k++) ui.rect(px + 380 + k * 52, y + 14, 44, 20, k < l ? green : V3(0.18f, 0.2f, 0.24f), k < l ? 0.95f : 0.8f);
        ui.text(px + 600, y + 14, 2.2f, l ? green : dim, upg::STAGE[l]);
        if (l < upg::MAXLV) { snprintf(b, sizeof b, "%s: %d", upg::STAGE[l + 1], upg::COST[l]); ui.text(px + 828, y + 14, 2.2f, upg::pts >= upg::COST[l] ? (s ? yel : white) : V3(0.75f, 0.35f, 0.3f), b, 2); }
        else ui.text(px + 828, y + 14, 2.2f, green, "DONE", 2);
    }
    if (T - msgT < 4) ui.text(Wd / 2, 602, 3.0f, org, msg, 1, clampf((4 - (T - msgT)) * 2, 0, 1));
    if (!touchOn) ui.text(Wd / 2, Hd - 56, 2.3f, white, P("UP / DOWN: PART     ENTER: FIT THE NEXT STAGE     LEFT / RIGHT: CAR     ESC: MAP", "{DPAD} PART AND CAR     {A} FIT IT     {B} MAP"), 1);
}
static void key(SDL_Keycode k) {
    auto blip = [] { tone(700, 0.08f, 0.3f, 2); };
    if (story) {   // the story: ENTER on, ESC past it
        if (k == SDLK_RETURN || k == SDLK_SPACE) { blip(); if (++page >= storyPages()) { if (story == STORY_INTRO) seen = true; story = 0; save(); } }
        else if (k == SDLK_ESCAPE) { blip(); if (story == STORY_INTRO) seen = true; story = 0; save(); }
        return;
    }
    if (garage) { garageKey(k); return; }
    const bool hasNew = progress() > 0;   // (a NEW GAME row, below FREE PLAY, once there is something to start over from)
    const int rows = nEvents(sel) + 2 + hasNew;   // (then the GARAGE (5.5.0), then FREE PLAY)
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
        int d = sel, s = k == SDLK_RIGHT ? 1 : -1;
        for (int i = 0; i < ND; i++) { d = (d + s + ND) % ND; if (unlocked(d)) break; }
        if (d != sel) { sel = d; blip(); show(sel); row = 0; for (int e = 0; e < nEvents(sel); e++) if (!((done[sel] >> e) & 1)) { row = e; break; } }
    }
    else if (k == SDLK_UP) { row = (row + rows - 1) % rows; blip(); newArmed = false; }
    else if (k == SDLK_DOWN) { row = (row + 1) % rows; blip(); newArmed = false; }
    else if (k == SDLK_RETURN || k == SDLK_SPACE) {
        if (row == nEvents(sel)) { tone(520, 0.12f, 0.4f, 2); garage = true; gRow = 0; return; }   // 5.5.0 the garage: parts for your car
        if (row == nEvents(sel) + 2) { if (!newArmed) { newArmed = true; msg = "ENTER AGAIN TO WIPE YOUR PROGRESS AND THE CITY'S MEMORY"; msgT = T; tone(300, 0.2f, 0.4f, 2); } else { tone(520, 0.12f, 0.4f, 2); newGame(); } return; }
        if (row == nEvents(sel) + 1) { tone(520, 0.12f, 0.4f, 2); freePlay(); }
        else if (trackOf(sel) < 0) { msg = "THIS DISTRICT'S TRACK IS MISSING"; msgT = T; tone(200, 0.3f, 0.4f, 2); }
        else if (evOpen(sel, row)) { tone(520, 0.12f, 0.4f, 2); tone(1040, 0.2f, 0.4f, 2, 0, 0.08f); if (water(sel)) start(sel, row); else pickCar(sel, row); }
        else { msg = "FINISH THE EVENT ABOVE FIRST"; msgT = T; tone(200, 0.3f, 0.4f, 2); }
    }
    else if (k == SDLK_ESCAPE) { blip(); leave(); }
}

// ---- the story pages (the first time, and the ending)
struct Page { const char* title; const char* lines[5]; };
static const Page INTRO[3] = {
    { "FOG CITY", { "THE WARDENS CAME IN WITH THE FOG AND OUTLAWED RACING.", "ROADBLOCKS ON THE STREETS. DRONES OVER THE GRAVEL.", "THE CITY WENT QUIET.", "", "NOT EVERYONE STOPPED DRIVING." } },
    { "SIX DISTRICTS", { "EACH ISLAND HAS THREE COURSES: THE ROAD, THE GRAVEL, THE RALLY.", "WIN THEM BACK ONE RACE AT A TIME.", "TAKE A DISTRICT'S THREE AND THE NEXT ONE OPENS.", "", "TAKE ALL SIX AND THE SPACE RING OPENS. WIN THAT ONE." } },
    { "HOW IT WORKS", { "ROAD AND GRAVEL: FINISH IN THE TOP THREE.", "THE RALLY: WIN IT. MIND THE JUMPS.", "NO GUNS. JUST DRIVING.", "", "PICK A DISTRICT ON THE MAP AND GO." } } };
static void drawStory(float Wd, float Hd) {
    char b[160]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.6f, 0.63f, 0.7f), green(0.4f, 1, 0.55f);
    ui.rect(0, 0, Wd, Hd, V3(0, 0, 0), 0.78f);
    float y = Hd / 2 - 170; const int np = storyPages();
    if (story == STORY_INTRO) {
        const Page& P = INTRO[std::min(page, 2)]; ui.text(Wd / 2, y, 5, yel, P.title, 1, 1, 0.12f);
        for (int i = 0; i < 5; i++) ui.text(Wd / 2, y + 90 + i * 38, 2.5f, i == 4 ? white : V3(0.82f, 0.85f, 0.9f), P.lines[i], 1);
    } else if (page == 0) {
        ui.text(Wd / 2, y, 5.5f, green, "FOG CITY IS FREE", 1, 1, 0.12f);
        const char* L[5] = { "THE WARDENS PACK UP THEIR ROADBLOCKS AND LEAVE.", "THE FOG LIFTS OFF THE BAY FOR THE FIRST TIME IN YEARS.", "THE ROADS ARE OPEN AGAIN, AND EVERYONE KNOWS WHO OPENED THEM.", "", "YOU DID." };
        for (int i = 0; i < 5; i++) ui.text(Wd / 2, y + 96 + i * 38, 2.5f, i == 4 ? yel : V3(0.82f, 0.85f, 0.9f), L[i], 1);
    } else if (page == 1) {   // what the city remembers of you: every district's file, added up
        int ev = 0; for (int d = 0; d < ND; d++) for (int e = 0; e < nEvents(d); e++) ev += (done[d] >> e) & 1;
        ui.text(Wd / 2, y, 4.2f, yel, "WHAT THE CITY REMEMBERS", 1, 1, 0.1f);
        struct R { const char* k; int v; } rows[3] = { { "EVENTS WON", ev }, { "RACES WON", wins }, { "PODIUMS", podiums } };
        for (int i = 0; i < 3; i++) { float ry = y + 84 + i * 40; ui.text(Wd / 2 - 20, ry, 2.6f, V3(0.82f, 0.85f, 0.9f), rows[i].k, 2); snprintf(b, sizeof b, "%d", rows[i].v); ui.text(Wd / 2 + 20, ry, 2.6f, white, b); }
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
    if (garage) { drawGarage(Wd, Hd); return; }   // (5.5.0 in place of the district's panel)
    // the picked district: its name, what it is, its events
    const District& D = DS[sel]; float px = Wd / 2 - 430, py = 222;
    ui.rect(px, py, 860, 340, V3(0.02f, 0.03f, 0.06f), 0.78f);
    ui.text(px + 24, py + 16, 4.2f, unlocked(sel) ? white : dim, D.name);
    ui.text(px + 24, py + 62, 2.2f, V3(0.75f, 0.8f, 0.9f), unlocked(sel) ? D.blurb : "TAKE THE DISTRICT BEFORE IT TO OPEN THIS ONE");
    if (trackOf(sel) < 0) ui.text(px + 24, py + 88, 2.0f, red, "ITS TRACK IS MISSING FROM YOUR TRACKS FOLDER");
    const bool hasNew = progress() > 0; if (hasNew) ui.rect(px, py + 340, 860, 36, V3(0.02f, 0.03f, 0.06f), 0.78f);
    for (int e = 0; e <= nEvents(sel) + 1 + hasNew; e++) {
        float y = py + 112 + e * 44; bool s = e == row, fp = e == nEvents(sel) + 1;
        if (e == nEvents(sel)) { ui.rect(px + 16, y, 828, 38, s ? V3(0.10f, 0.32f, 0.55f) : V3(0.05f, 0.06f, 0.09f), s ? 0.92f : 0.6f);   // 5.5.0
            snprintf(b, sizeof b, "GARAGE  -  PARTS FOR THE %s", SPECS[selCar].name); ui.text(px + 40, y + 9, 2.5f, s ? yel : V3(1, 0.7f, 0.3f), b);
            snprintf(b, sizeof b, "%d POINTS", upg::pts); ui.text(px + 820, y + 9, 2.4f, s ? yel : dim, b, 2); continue; }
        if (e == nEvents(sel) + 2) { ui.rect(px + 16, y, 828, 38, s ? V3(0.10f, 0.32f, 0.55f) : V3(0.05f, 0.06f, 0.09f), s ? 0.92f : 0.6f); ui.text(px + 40, y + 9, 2.5f, s ? (newArmed ? V3(1, 0.35f, 0.3f) : yel) : dim, newArmed ? "NEW GAME  -  ENTER AGAIN TO START OVER" : "NEW GAME  -  START THE STORY AGAIN"); continue; }
        ui.rect(px + 16, y, 828, 38, s ? V3(0.10f, 0.32f, 0.55f) : V3(0.05f, 0.06f, 0.09f), s ? 0.92f : 0.6f);
        if (fp) { ui.text(px + 40, y + 9, 2.5f, s ? yel : V3(0.5f, 0.9f, 1), "FREE PLAY  -  ANY CAR, ANY TRACK, ANY MODE"); continue; }
        bool dn = (done[sel] >> e) & 1, op = evOpen(sel, e);
        snprintf(b, sizeof b, "%d", e + 1); ui.text(px + 40, y + 9, 2.5f, s ? yel : dim, b, 1);
        ui.text(px + 66, y + 9, 2.5f, op ? (s ? white : V3(0.85f, 0.87f, 0.9f)) : dim, evName(sel, e));
        ui.text(px + 820, y + 9, 2.4f, dn ? green : op ? yel : dim, dn ? "DONE" : op ? "READY" : "LOCKED", 2);
    }
    if (T - msgT < 4) ui.text(Wd / 2, 602, 3.2f, org, msg, 1, clampf((4 - (T - msgT)) * 2, 0, 1));
    snprintf(b, sizeof b, "YOUR CAR: %s   %s", SPECS[selCar].name, upg::stagesOn(selCar) ? "" : "(STOCK)"); ui.text(Wd / 2, 640, 2.2f, dim, b, 1);
    if (!touchOn) ui.text(Wd / 2, Hd - 56, 2.3f, white, P("LEFT / RIGHT: DISTRICT     UP / DOWN: EVENT     ENTER: GO     ESC: TITLE", "{DPAD} DISTRICT AND EVENT     {A} GO     {B} TITLE"), 1);
}
}   // namespace camp
// 5.5.0 the AI racers' pace (upgrades.h): through the campaign 0.93 in the first district to 1.05 at the finale; the
// career's five races 0.95 to 1.05 (full parts are worth about a tenth off a lap: by the finale a stock car is that far behind). Anything else (and online) as it was. Points come from the campaign and the career
static float aiLevelNow() {
    if (netRace) return 1.0f;
    if (camp::on && camp::curD >= 0) return 0.93f + 0.02f * camp::curD + 0.006f * std::max(0, camp::curE);
    return 1.0f;
}
static void racePoints() { if (!netRace && camp::on && camp::curD >= 0) upg::earn(finalPlace, aiLevelNow()); }
