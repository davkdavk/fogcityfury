// upgrades.h - 5.5.0 points and parts (the user: "I want a points system with engine upgrades, turbo, tyres, engine etc
// and the AI racers tuned so that the later levels are harder and you need to have unlocked the parts to be competitive").
// Part of game.cpp, included before driving.h (stepPlayer drives on specFor), so it uses whatever is declared above it.
//
// Points come from the campaign's events and the career's races: more the higher you finish and the further on the race
// is (aiLevel: the same number that makes the field faster). They buy parts for the car you drive, each its own:
//   ENGINE   top speed            TURBO   pick-up (and a little traction)
//   TYRES    grip and turn-in, less lost off the road      GEARBOX & WEIGHT   pick-up, turn-in, a little top speed
// four stages each past stock (STREET, SPORT, RACE, PRO). Online every car is stock. Saved in fogcityfury.upgrades next
// to the save (not on the 360, which keeps no files).
#pragma once
namespace upg {
enum Part { ENGINE, TURBO, TYRES, GEAR, NPART };
static const int MAXLV = 4;
static const char* const PART_NAME[NPART] = { "ENGINE", "TURBO", "TYRES", "GEARBOX & WEIGHT" };
static const char* const PART_DOES[NPART] = { "TOP SPEED", "PICK-UP", "GRIP AND TURN-IN", "PICK-UP AND TURN-IN" };
static const char* const STAGE[MAXLV + 1] = { "STOCK", "STREET", "SPORT", "RACE", "PRO" };
static const int COST[MAXLV] = { 100, 220, 400, 650 };      // (to the next stage from 0, 1, 2, 3)
static int pts = 0, got = 0, gotTotal = 0, bought = 0;    // (got: the last race's; tests: gotTotal, bought)
static uint8_t lv[NALLCARS][NPART] = {};
static bool forceStock = false;                           // (--stock: tests, the stock car's pace)
static int cliLv = -1;                                    // (--upg N: tests, every part at stage N)

static int level(int car, int p) { if (cliLv >= 0) return std::min(cliLv, MAXLV); return car >= 0 && car < NALLCARS ? lv[car][p] : 0; }
static bool apply() { return !netRace && !forceStock; }
// the car you drive, with its parts: the numbers stepPlayer drives on
static CarSpec specFor(const Car& c) {
    CarSpec S = SPECS[c.type];
    if (&c != &player || !apply()) return S;
    const float e = (float)level(c.type, ENGINE), t = (float)level(c.type, TURBO), y = (float)level(c.type, TYRES), g = (float)level(c.type, GEAR);
    S.top *= 1 + 0.045f * e + 0.012f * g;
    S.acc *= 1 + 0.075f * t + 0.04f * g; S.trac *= 1 + 0.02f * t;
    S.grip *= 1 + 0.05f * y; S.gF *= 1 + 0.045f * y; S.gR *= 1 + 0.045f * y; S.offroad *= 1 - 0.06f * y;
    S.turn *= 1 + 0.025f * y + 0.03f * g;
    return S;
}
static float topK(int car) { return 1 + 0.045f * level(car, ENGINE) + 0.012f * level(car, GEAR); }   // (the HUD's speed, the AI's yardstick)
static int stagesOn(int car) { int n = 0; for (int p = 0; p < NPART; p++) n += level(car, p); return n; }

// points for a race: a place's worth, the further on the bigger
static int award(int place, float aiLevel) {
    static const int BY[8] = { 100, 70, 50, 40, 32, 26, 20, 15 };
    const int base = place >= 1 ? BY[std::min(place, 8) - 1] : 10;
    return (int)(base * (1.0f + 3.0f * std::max(0.0f, aiLevel - 0.93f) / 0.12f) + 0.5f);   // (x1 in the first district, x4 at the finale)
}

static std::string path() { std::string p = savePath(); return p.substr(0, p.size() - 3) + "upgrades"; }
static void save() {
#ifndef FCF_GFX_XSDK
    if (noSave) return; FILE* f = fopen(path().c_str(), "w"); if (!f) return;
    fprintf(f, "pts %d\n", pts);
    for (int c = 0; c < NALLCARS; c++) fprintf(f, "car %d %d %d %d %d\n", c, lv[c][0], lv[c][1], lv[c][2], lv[c][3]);
    fclose(f);
#endif
}
static void load() {
#ifndef FCF_GFX_XSDK
    if (noSave) return; FILE* f = fopen(path().c_str(), "r"); if (!f) return; int x = 0;
    if (fscanf(f, " pts %d", &x) == 1) pts = std::max(0, x);
    int c, a, b, d, e; while (fscanf(f, " car %d %d %d %d %d", &c, &a, &b, &d, &e) == 5) if (c >= 0 && c < NALLCARS) { int v[4] = { a, b, d, e }; for (int p = 0; p < NPART; p++) lv[c][p] = (uint8_t)std::max(0, std::min(MAXLV, v[p])); }
    fclose(f);
#endif
}
static void earn(int place, float aiLevel) { got = award(place, aiLevel); pts += got; gotTotal += got; save(); }
static bool buy(int car, int p) {
    if (car < 0 || car >= NALLCARS || p < 0 || p >= NPART || lv[car][p] >= MAXLV) return false;
    const int c = COST[lv[car][p]]; if (pts < c) return false;
    pts -= c; lv[car][p]++; bought++; save(); return true;
}
}   // namespace upg
