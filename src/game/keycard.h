// keycard.h - 7.0.4 F1: every control on one screen, in a race, on foot, in the battle royale and from the menus.
// It shows the keys as they are set now, or the pad's buttons when a pad is in hand. Offline the game waits; online it runs on behind.
// Part of game.cpp: after settings.h (binds, P) and br.h, before hud.h, which draws it.
#pragma once
static void panel(float x, float y, float w, float h, float a);   // (hud.h)
namespace keycard {
static bool up = false; static State at = TITLE; static bool waits = false;   // (at: the screen it is over; waits: the game was running and stands still for it)
static bool online() { return netRace || (br::on && br::net); }
static bool shown() { if (up && state != at) up = false; return up; }   // (whatever else changed the screen put it away)
static void open() { waits = state == RACE && !online(); if (waits) state = PAUSED; at = state; up = true; tone(700, 0.08f, 0.3f, 2); }
static void close() { up = false; if (waits && state == PAUSED) state = RACE; waits = false; tone(520, 0.06f, 0.25f, 2); }
// true: the card had the key. Online only F1 and ESC are its own: you may have to run while you read
static bool key(SDL_Keycode k) {
    if (!shown()) { if (k != SDLK_F1 || !(state == RACE || state == OPTS || (state == PAUSED && online()))) return false; open(); return true; }
    if (k == SDLK_F1 || k == SDLK_ESCAPE) { close(); return true; }
    if (at == RACE) return false;
    if (k == SDLK_RETURN && at == PAUSED && !online()) { up = waits = false; optReturn = PAUSED; state = OPTS; optPage = optRow = 0; optCapture = false; tone(700, 0.08f, 0.3f, 2); }   // to the page that changes them
    else if (k == SDLK_RETURN) close();
    return true;
}

// a key's name, short enough for a row
static std::string nm(int sc) {
    std::string s = keyName(sc); auto cut = [&](const char* a, const char* b) { const size_t i = s.find(a); if (i != std::string::npos) s.replace(i, strlen(a), b); };
    cut("LEFT ", "L "); cut("RIGHT ", "R "); cut("KEYPAD ", "NUM "); cut("BACKSPACE", "BKSP"); return s;
}
static std::string of(int b) { std::string s; for (int c = 0; c < 2; c++) if (binds[b][c]) s += (s.empty() ? "" : " / ") + nm(binds[b][c]); return s.empty() ? "NOT SET" : s; }
static std::string two(int a, int b) { std::string s; for (int c = 0; c < 2; c++) if (binds[a][c] && binds[b][c]) s += (s.empty() ? "" : " / ") + nm(binds[a][c]) + " " + nm(binds[b][c]); return s.empty() ? of(a) + " " + of(b) : s; }
struct Row { const char* what; std::string key; const char* pad; };   // (pad: 0, it has none)
struct Part { const char* head; std::vector<Row> rows; bool now; };

static std::vector<Part> parts() {
    const bool walk = me.on && !jet::isRiding(), drop = br::on, play = viewState() == RACE || viewState() == PAUSED; std::vector<Part> v;
    v.push_back({ "DRIVING", { { "STEER", two(B_LEFT, B_RIGHT), "{LS}" }, { "ACCELERATE", of(B_GAS), "{RT} / {A}" }, { "BRAKE / REVERSE", of(B_BRAKE), "{LT} / {B}" },
        { "HANDBRAKE (DRIFT)", of(B_HB), "{X}" }, { "NITRO", of(B_NITRO), "{RB}" }, { "FIRE A ROCKET", of(B_FIRE), "{LB}" }, { "USE SHIELD / GHOST", of(B_ITEM), "{DPAD} UP" },
        { "SWITCH SHIELD / GHOST", of(B_ITEMSEL), "{DPAD} SIDEWAYS" }, { "CAMERA", of(B_CAM), "{Y}" }, { "BACK ON THE ROAD", of(B_RESET), "{BACK}" }, { "GET OUT / IN", of(B_EXIT), "{DPAD} DOWN" },
        { "RAMP (HOLD: JUMP), ROAMING", of(B_CRAFT), "{RS}" } }, play && !walk });
    v.push_back({ "ON FOOT", { { "MOVE", two(B_GAS, B_BRAKE) + "  " + two(B_LEFT, B_RIGHT), "{LS}" }, { "LOOK", "MOUSE", "RIGHT STICK" }, { "FIRE", "L MOUSE / " + of(B_FIRE), "{RT}" },
        { "AIM (HOLD)", "R MOUSE", "{LT} / {LB}" }, { "RELOAD", of(B_RELOAD), "{X}" }, { "PICK A GUN", "1 TO 6 / WHEEL", "{RB}" }, { "LAST GUN", of(B_WEAPON), "{Y}" },
        { "RUN (HOLD)", of(B_NITRO), "{LS} CLICK" }, { "JUMP", of(B_HB), "{A}" }, { "CROUCH, SLIDE IF RUNNING", of(B_CAM) + " / CTRL", "{B}" }, { "ROLL", "V / L ALT", "{RS} CLICK" },
        { "PUNCH", "Q", 0 }, { "GRENADE", "G", "{DPAD} UP" } }, play && walk });
    v.push_back({ "BATTLE ROYALE", { { "JUMP OUT OF THE PLANE", of(B_HB), "{A}" }, { "DIVE", of(B_GAS), "{LS} UP" }, { "OPEN / CUT THE CANOPY", of(B_HB), "{A}" }, { "TAKE A CAR OR JETSKI", of(B_EXIT), "{DPAD} DOWN" },
        { "USE A MEDKIT", "7", "{DPAD} DOWN" }, { "IR GOGGLES", "H", "{DPAD} RIGHT" }, { "HEAT IN THE SCOPE", "THE GUN'S NUMBER", "{DPAD} LEFT" }, { "AIRSTRIKE (5 KILLS)", "B", 0 },
        { "CALL A LIFT / GO", of(B_EXIT), "{DPAD} DOWN / {X}" }, { "PICK A FLOOR", "WHEEL / PAGE UP DOWN", "{DPAD} UP DOWN" } }, play && drop });
    v.push_back({ "ANY TIME", { { "PAUSE", "ESC", "{START}" }, { "MUSIC", "M", 0 }, { "FULL SCREEN", "F11", 0 }, { "FRAME TIMER", "F3", 0 }, { "CONSOLE", "KEY UNDER ESC", 0 } }, false });
    return v;
}
static int rowsShown = 0;   // (tests)
static void draw() {
    if (!shown()) return;
    const float Wd = ui.W, Hd = ui.H, k = std::min(1.0f, (Wd - 40) / 1240.0f), w = 400 * k, gap = 20 * k, x0 = Wd / 2 - (w * 3 + gap * 2) / 2, rh = 27; const V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.72f, 0.75f, 0.82f), blue(0.75f, 0.88f, 1);
    ui.rect(0, 0, Wd, Hd, V3(0.01f, 0.015f, 0.03f), at == RACE ? 0.55f : 0.72f); ui.text(Wd / 2, 34, 6, yel, "CONTROLS", 1, 1, 0.12f);
    const std::vector<Part> v = parts(); rowsShown = 0; float under = 0;
    auto part = [&](const Part& p, float x, float y) {
        int n = 0; for (const Row& r : p.rows) n += !padUI || r.pad; const float h = 48 + n * rh; panel(x, y, w, h, p.now ? 0.9f : 0.72f);
        ui.text(x + 16 * k, y + 14, 3 * k, p.now ? yel : white, p.head); float ry = y + 44;
        for (const Row& r : p.rows) { if (padUI && !r.pad) continue; const std::string key = padUI ? r.pad : r.key; const float room = w - 32 * k, a = ui.textW(r.what, 2.1f * k), b = ui.textW(key.c_str(), 2.1f * k), sq = std::min(1.0f, (room - a - 14 * k) / std::max(b, 1.0f));   // (a long one is drawn smaller, never over its neighbour)
            ui.text(x + 16 * k, ry + 3, 2.1f * k, dim, r.what); ui.text(x + w - 16 * k, ry + 3 + (1 - sq) * 6, 2.1f * k * std::max(sq, 0.5f), p.now ? white : blue, key.c_str(), 2); ry += rh; rowsShown++; }
        return y + h; };
    part(v[0], x0, 104); part(v[1], x0 + w + gap, 104); under = part(v[2], x0 + 2 * (w + gap), 104); part(v[3], x0 + 2 * (w + gap), under + 14);
    if (at == PAUSED && !online()) ui.text(Wd / 2, 664, 2.6f, white, P("ENTER: CHANGE THE KEYS     F1: BACK TO THE GAME", "{A} CHANGE THE KEYS     {B} BACK TO THE GAME"), 1);
    else ui.text(Wd / 2, 664, 2.6f, white, at == RACE ? "F1: CLOSE     (ONLINE, THE GAME GOES ON)" : P("F1: BACK", "{B} BACK"), 1);
}
}   // namespace keycard
