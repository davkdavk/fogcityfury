// lesson.h - 6.1 HOW TO PLAY: a lesson at the wheel, and a page a mode. Part of game.cpp, which includes it after portal.h
// and before update.h: one translation unit, so this uses whatever is declared above it.
//
// From the front menu (DOWN, or H): titlePage 3, a list with a few lines on each thing. Its first row is the lesson: free
// roam on Hilltop Heights with nothing else going on, one thing to do at a time, each done by doing it (never by
// pressing OK): drive, turn, brake, slide, nitro, a rocket, back on the road, out of the car, a mini Warden to shoot, back
// in, and then a Warden's rocket goes astray and brings a tower down beside the road. The keys named are the player's own
// (settings.h), a gamepad's or the touch buttons'. ENTER (D-pad left) skips a step. You can't be killed in it, and it
// leaves the campaign and your records alone.
#pragma once
namespace lesson {
enum Step { GO, TURN, STOP, SLIDE, BOOST, ROCKET, ONROAD, OUT, SHOOT, BACKIN, TOWER, END, NSTEP };
static int step_ = 0, doneN = 0, skips = 0, row = 0;   // (doneN: steps done by doing them; skips: steps skipped. row: titlePage 3's)
static float t = 0, amount = 0, flash = 0; static int base = 0; static float yaw0 = 0, towerT = -1; static V3 towerAt; static int landTries = 0;
static int cliAt = -1;   // (--lesson N)
static int oldMode = 0, oldTrack = 0, oldWeather = 0, oldCourse = 0, oldLaps = 0;

// what to press, as the player has it: a key by its name, a gamepad's button, or what the touch button says
static std::string nm(int b, const char* pad, const char* touch) { return touchOn ? touch : padUI ? pad : keyName(binds[b][0] ? binds[b][0] : binds[b][1]); }
static std::string gas() { return nm(B_GAS, "RT", "GAS"); }
static std::string brk() { return nm(B_BRAKE, "LT", "BRAKE"); }
static std::string out() { return nm(B_EXIT, "{DPAD} DOWN", me.on ? "CAR" : "OUT"); }
static std::string turn() { return touchOn ? (optTouchSteer == 1 ? "< AND >" : "THE LEFT STICK") : padUI ? "{LS}" : std::string(keyName(binds[B_LEFT][0] ? binds[B_LEFT][0] : binds[B_LEFT][1])) + " AND " + keyName(binds[B_RIGHT][0] ? binds[B_RIGHT][0] : binds[B_RIGHT][1]); }

static void words(std::string& head, std::string& say2) {
    switch (step_) {
    case GO:     head = "HOLD " + gas() + " TO DRIVE"; say2 = "GET UP TO 80 KM/H. THE WHOLE ISLAND IS YOURS, NOT ONLY THE ROAD."; break;
    case TURN:   head = "STEER WITH " + turn(); say2 = "TAKE IT ROUND A BEND, OR ACROSS THE GRASS."; break;
    case STOP:   head = "HOLD " + brk() + " TO STOP"; say2 = "KEEP HOLDING IT AND YOU GO BACKWARDS."; break;
    case SLIDE:  head = nm(B_HB, "{X}", "DRIFT") + " IS THE HANDBRAKE"; say2 = "GET SOME SPEED, STEER, AND HOLD IT: THE BACK SLIDES ROUND."; break;
    case BOOST:  head = nm(B_NITRO, "{RB}", "NITRO") + " IS NITRO"; say2 = "HOLD IT WHILE YOU ACCELERATE. IT FILLS UP AGAIN BY ITSELF."; break;
    case ROCKET: head = nm(B_FIRE, "{LB}", "ROCKET") + " FIRES A ROCKET"; say2 = "IT CHASES WHOEVER IS AHEAD. GREEN CRATES ON THE ROAD HOLD MORE."; break;
    case ONROAD: head = nm(B_RESET, "{BACK}", "RESET") + " PUTS YOU BACK ON THE ROAD"; say2 = "FOR WHEN YOU ARE STUCK, UPSIDE DOWN OR LOST. TRY IT NOW."; break;
    case OUT:    head = "STOP, THEN " + out() + " TO GET OUT"; say2 = "YOU CAN LEAVE THE CAR ALMOST ANYWHERE."; break;
    case SHOOT:  head = touchOn ? "FIRE SHOOTS, AIM TAKES AIM" : padUI ? "HOLD LT TO AIM, RT TO FIRE" : "HOLD THE RIGHT MOUSE BUTTON TO AIM, LEFT TO FIRE";
                 say2 = "A MINI WARDEN HAS LANDED UNDER THE RED LIGHT. " + (touchOn ? std::string("THE LEFT STICK WALKS.") : padUI ? std::string("{LS} WALKS, {A} JUMPS.") : std::string("W A S D WALKS, SPACE JUMPS.")); break;
    case BACKIN: head = "WALK TO YOUR CAR, THEN " + out(); { char b[64]; snprintf(b, sizeof b, "IT IS %d M AWAY, UNDER THE GREEN LIGHT.", (int)flatDist(me.pos, player.pos)); say2 = b; } break;
    case TOWER:  head = towerT < 0 ? "NOW DRIVE. WATCH THE SKYLINE." : "AND SOMETIMES THAT HAPPENS"; say2 = "THE BIG WARDENS ARE NOT GOOD SHOTS."; break;
    default:     head = "THAT IS ALL YOU NEED"; say2 = "WIN THE CITY BACK IN THE CAMPAIGN, OR DROP INTO A BATTLE ROYALE."; break;
    }
}
static void enterStep(int s) {
    step_ = s; t = amount = 0; landTries = 0; yaw0 = player.yaw; towerT = -1;
    switch (s) {
    case BOOST: player.nitro = 1; player.nitroLock = false; base = tm.boosts; break;
    case ROCKET: ammo = std::max(ammo, 3); base = tm.rocketsFired; break;
    case ONROAD: base = tm.resets; break;
    case SHOOT: base = mini::killed; break;
    default: break;
    }
}
static void done() { doneN++; flash = 1; tone(660, 0.1f, 0.4f, 2); tone(990, 0.2f, 0.4f, 2, 0, 0.09f); enterStep(step_ + 1); }
static void skip() { if (step_ >= END) return; skips++; tone(500, 0.08f, 0.3f, 2);
    if (step_ == OUT) { enterStep(TOWER); return; }   // (not getting out: nothing to shoot, nor to walk back to)
    if ((step_ == SHOOT || step_ == BACKIN) && me.on) { footEnterCar(); enterStep(TOWER); return; }
    enterStep(step_ + 1); }

static void begin() {
    oldMode = selMode; oldTrack = selTrack; oldWeather = selWeather; oldCourse = selCourse; oldLaps = selLaps;
    lessonOn = true; doneN = skips = 0; pendingTrack = -1; footReset(); showdownOn = false; champOn = false; selTrack = 0; selMode = 1; selCourse = 0; if (W.id != 0 || W.preview) loadTrack(0);
    selWeather = W_CLEAR; weather = selWeather; startRace(); sayClear(); flash = 0; enterStep(GO);
}
static void finish(bool campaign) {   // out of it, everything as it was before
    if (!lessonOn) return; lessonOn = false; optLesson = 1; saveCfg(); footReset(); sayClear(); rockets.clear(); miniReset(); exploreMode = false;
    selMode = oldMode; selTrack = oldTrack; selWeather = oldWeather; selCourse = oldCourse; selLaps = oldLaps; weather = selWeather; settleWeather();
    titlePage = campaign ? 0 : 3; titleSel = campaign ? 0 : 2; row = 0; if (campaign) camp::open(true); else { state = TITLE; setupCars(false); }
}
static bool atEnd() { return lessonOn && step_ == END; }

// the tower: the nearest tall building ahead, a little off the road, that you will be able to see come down
static bool findTower(V3& at) {
    int best = -1; float bs = 1e9f; const V3 fw = yawDir(player.yaw); const float near0 = 80 + fabsf(player.vf) * 3;   // (still ahead of you when it goes, two seconds on, and for a while after)
    for (int i = 0; i < (int)W.lots.size(); i++) { const World::Lot& l = W.lots[i]; const float h = l.top - l.gy; if (h < 16 || fall::fallen(i)) continue;
        const V3 d(l.x - player.pos.x, 0, l.z - player.pos.z); const float ah = dot(d, fw), side = fabsf(d.x * fw.z - d.z * fw.x); if (ah < near0 || ah > near0 + 170 || side < 12 || side > ah * 0.4f) continue;
        const float sc = fabsf(ah - near0 - 45) + side - std::min(h, 45.0f) * 1.5f; if (sc < bs) { bs = sc; best = i; } }
    if (best < 0) return false; const World::Lot& l = W.lots[best]; at = V3(l.x, l.top, l.z); return true;
}
static void beam(V3 at, V3 col, float dt) { if (grng.f() < dt * 30) spawn(at + V3(grng.r(-0.3f, 0.3f), 3 + grng.r(0, 40), grng.r(-0.3f, 0.3f)), V3(0, 6, 0), 0.8f, 0.45f, 0, col, 0.9f, 1, 0); }

static void step(float dt) {   // each frame (update.h)
    if (!lessonOn) return;
    if (state != RACE && state != PAUSED && state != OPTS) { lessonOn = false; optLesson = 1; return; }   // (left some other way)
    if (state != RACE) return;
    t += dt; flash = std::max(0.0f, flash - dt * 1.5f);
    // nothing else going on: no other Wardens dropping in or on the roofs, and nobody gets hurt
    mini::spawnT = std::max(mini::spawnT, 60.0f); mini::roofT = 60; player.hp = std::max(player.hp, 60.0f); if (me.on) me.hp = std::max(me.hp, 50.0f);
    if (me.on && step_ < OUT) footEnterCar();   // (out before its time: straight back in)
    if (player.dead) return;
    const float v = fabsf(player.vf); auto to = [&](float k) { amount = std::max(amount, clampf(k, 0, 1)); return amount >= 1; };
    switch (step_) {
    case GO: if (to(player.vf * 3.6f / 80)) done(); break;
    case TURN: { const float d = fabsf(wrapPi(player.yaw - yaw0)); if (v > 5) amount += std::min(d, 0.1f) / 1.2f; yaw0 = player.yaw; if (amount >= 1 && t > 1.5f) done(); break; }
    case STOP: if (player.braking || t > 1) amount = std::max(amount, clampf(1 - v / 20, 0, 1) * (v < 1.2f ? 1.0f : 0.95f)); if (v < 1.2f && t > 0.8f) done(); break;
    case SLIDE: if (player.hbK > 0.4f && v > 7 && fabsf(player.steer) > 0.08f) amount += dt / 0.6f; if (amount >= 1) done(); break;   // (6.2 0.6 s of it, not 0.8: the car is round and slow before that)
    case BOOST: if (player.boost > 0.25f) amount += dt / 1.2f; if (amount >= 1 || (tm.boosts > base && player.nitro < 0.3f)) done(); break;
    case ROCKET: ammo = std::max(ammo, 1); if (tm.rocketsFired > base) { ammo = std::max(ammo, 2); done(); } break;
    case ONROAD: if (tm.resets > base) done(); break;
    case OUT: if (me.on) { me.ammo[G_RIFLE] = std::max(me.ammo[G_RIFLE], 240); fillMags(me); selectGun(me, G_RIFLE); done(); } break;
    case SHOOT: {
        if (!me.on) { enterStep(OUT); break; }   // (back in the car: out again)
        if (mini::killed > base) { done(); break; }
        me.ammo[G_RIFLE] = std::max(me.ammo[G_RIFLE], 90);
        if (mini::alive() == 0 && t > 0.6f && landTries < 40) { landTries++; mini::now = true; }
        for (int i = 1; i < NSLOT; i++) { Fighter& f = fighters[i]; if (f.on && f.mini && f.alive) { f.hp = std::min(f.hp, 45.0f); beam(f.pos, V3(4, 0.5f, 0.3f), dt); amount = clampf(1 - f.hp / 45, 0, 0.95f); } }
        break; }
    case BACKIN: beam(player.pos, V3(0.4f, 3.5f, 0.8f), dt); if (!me.on) done(); break;
    case TOWER:
        if (towerT < 0) { if (v > 9 && t > 1.5f && findTower(towerAt)) { towerT = 0; base = fall::fallenTotal;
                const V3 from = towerAt + V3(player.pos.x - towerAt.x, 0, player.pos.z - towerAt.z) * -0.35f + V3(0, 75, 0);   // (from beyond it, high up, so you see it come)
                Rocket r{ from, norm(towerAt - from) * 42, 8.0f, -1 }; r.owner = -2; r.aimed = true; r.aim = towerAt; r.fells = true; rockets.push_back(r); tone(420, 0.55f, 0.6f, 1, 3800); say("WARDEN MISFIRE!", SAY_WARN, 2.6f); } }
        else { towerT += dt; amount = clampf(towerT / 7, 0, 1); if (towerT > 7 || (towerT > 9 && fall::fallenTotal == base)) done(); }
        break;
    default: break;
    }
}

// ---- drawn: the card at the top while you drive, and the page on the front menu
static void hud(float Wd) {
    if (!lessonOn) return; std::string a, b; words(a, b); const V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.72f, 0.76f, 0.84f);
    const float w = std::min(880.0f, Wd - 40), x = Wd / 2 - w / 2, y = touchOn ? 104 : 20; auto fit = [&](const std::string& s, float sc, float room) { const float tw = ui.textW(s.c_str(), sc); return tw > room ? sc * room / tw : sc; };
    panel(x, y, w, 112, 0.78f); if (flash > 0) ui.rect(x, y, w, 112, V3(0.3f, 1, 0.5f), flash * 0.25f);
    ui.text(Wd / 2, y + 16, fit(a, 4.2f, w - 40), yel, a.c_str(), 1); ui.text(Wd / 2, y + 58, fit(b, 2.4f, w - 40), white, b.c_str(), 1);
    if (step_ < END) { const float bw = w - 260, bx = Wd / 2 - bw / 2; ui.rect(bx, y + 93, bw, 6, V3(0.2f, 0.22f, 0.28f), 0.9f); ui.rect(bx, y + 93, bw * clampf(amount, 0, 1), 6, V3(0.35f, 0.95f, 0.5f), 1);
        char n[32]; snprintf(n, sizeof n, "%d OF %d", step_ + 1, (int)END); ui.text(x + 16, y + 88, 2.0f, dim, n); if (!touchOn) ui.text(x + w - 16, y + 88, 2.0f, dim, P("ENTER: SKIP", "{DPAD} LEFT: SKIP"), 2); }
    else if (!touchOn) ui.text(Wd / 2, y + 86, 2.4f, V3(0.5f, 0.9f, 1), P("ENTER: THE CAMPAIGN     ESC: THE FRONT MENU     OR JUST KEEP DRIVING", "{A} THE CAMPAIGN     {B} THE FRONT MENU     OR JUST KEEP DRIVING"), 1);
}
static const int NROW = 7; static const char* const ROWS[NROW] = { "LEARN AT THE WHEEL", "RACING", "BATTLE ROYALE", "THE GAUNTLET", "ON FOOT", "FREE ROAM", "BACK" };
static std::vector<std::string> page(int r) {
    const std::string nitro = nm(B_NITRO, "{RB}", "NITRO"), fire = nm(B_FIRE, "{LB}", "ROCKET"), exit = nm(B_EXIT, "{DPAD} DOWN", "OUT");
    switch (r) {
    case 0: return { "ABOUT THREE MINUTES, ON AN EMPTY ISLAND.", "DRIVE, SLIDE, USE NITRO, FIRE A ROCKET,", "GET OUT AND WIN A FIGHT.", "", "YOU CAN'T LOSE, AND YOU CAN SKIP ANY PART.", optLesson ? "YOU HAVE DONE THIS ONE. DO IT AGAIN ANY TIME." : "START HERE IF YOU ARE NEW." };
    case 1: return { "PASS THE CHECKPOINTS IN ORDER. EACH ADDS TIME.", "ACCELERATE JUST BEFORE THE LIGHTS GO GREEN", "FOR A ROCKET START.", nitro + ": NITRO. IT ONLY WORKS WITH WHEELS DOWN.", "RAIN AND STORMS TAKE YOUR GRIP. BRAKE EARLIER.", "THE CAMPAIGN: SIX DISTRICTS, THREE RACES IN EACH." };
    case 2: return { "JUMP FROM THE PLANE, THEN OPEN THE CANOPY.", "WALK INTO A CRATE TO OPEN IT: GUNS AND ARMOUR.", "STAY INSIDE THE RING. THE FOG OUTSIDE HURTS.", exit + " AT A CAR OR A JETSKI: TAKE IT.", "FIVE KILLS EARN AN AIRSTRIKE.", "THE LAST ONE STANDING WINS." };
    case 3: return { "THE FIRST TIME YOU GO DOWN, YOU GET ONE DUEL.", "YOU BOTH START WITH NOTHING.", "FOUR GUNS AND TWO MEDKITS LIE IN THE MAP.", "WIN AND YOU DROP BACK INTO THE MATCH.", "IT SHUTS LATE IN THE MATCH: THEN DOWN IS OUT.", "PICK ITS MAP ON THE BATTLE ROYALE MENU." };
    case 4: return { touchOn ? "FIRE SHOOTS, AIM TAKES AIM." : padUI ? "LT AIMS, RT FIRES, {X} RELOADS." : "RIGHT MOUSE AIMS, LEFT FIRES, " + nm(B_RELOAD, "", "") + " RELOADS.", nm(B_NITRO, "{RB}", "RUN") + (padUI && !touchOn ? " CHANGES GUN, {Y} IS YOUR LAST GUN." : " RUNS. IT USES UP YOUR STAMINA."),
        touchOn ? "CROUCH WHILE RUNNING TO SLIDE." : padUI ? "{A} JUMPS, {B} CROUCHES. CROUCH RUNNING TO SLIDE." : nm(B_HB, "", "") + " JUMPS, " + nm(B_CAM, "", "") + " CROUCHES. CROUCH RUNNING TO SLIDE.", "AIM FOR THE HEAD. A HELMET STOPS THE FIRST ONE.", "MEDKITS GIVE BACK 50.", exit + " BY YOUR CAR GETS YOU BACK IN." };
    case 5: return { "NO CLOCK AND NO TRAFFIC.", "FIND THE FIVE HIDDEN KEYS ON EACH ISLAND.", "SHOOT MINI WARDENS AND PICK UP THEIR FLOWERS:", "FLOWERS EARN LASTING BONUSES.", "DON'T RUN THEM OVER. A BIG WARDEN FIRES BACK.", "LOOK FOR THE GOLDEN UFO." };
    default: return { "TO THE FRONT MENU." };
    }
}
static void drawPage(float Wd) {
    const V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.62f, 0.64f, 0.7f); const float w = std::min(1100.0f, Wd - (touchOn ? 380 : 40)), x = Wd / 2 - w / 2, lw = w * 0.36f;
    ui.rect(x, 84, w, 590, V3(0.03f, 0.04f, 0.07f), 0.94f); ui.text(Wd / 2, 104, 5.0f, yel, "HOW TO PLAY", 1);
    for (int r = 0; r < NROW; r++) { const bool on = r == row; const float y = 176 + r * 58; ui.rect(x + 20, y, lw - 30, 48, on ? V3(0.10f, 0.32f, 0.55f) : V3(0.06f, 0.07f, 0.11f), 0.95f); float sc = 2.8f, tw = ui.textW(ROWS[r], sc); if (tw > lw - 60) sc *= (lw - 60) / tw; ui.text(x + 36, y + 14, sc, on ? white : V3(0.75f, 0.78f, 0.84f), ROWS[r]); }
    const float px = x + lw + 14, pw = w - lw - 40; const auto L = page(row); ui.text(px, 184, 3.6f, yel, ROWS[row]);
    float sc = 2.5f; for (const auto& s : L) { const float tw = ui.textW(s.c_str(), 2.5f); if (tw > pw) sc = std::min(sc, 2.5f * pw / tw); }
    for (size_t i = 0; i < L.size(); i++) ui.text(px, 244 + i * 46.0f, sc, white, L[i].c_str());
    if (!touchOn) ui.text(Wd / 2, 634, 2.3f, V3(0.75f, 0.8f, 0.9f), row == 0 ? P("UP / DOWN: CHOOSE     ENTER: START THE LESSON     ESC: BACK", "{DPAD} CHOOSE     {A} START THE LESSON     {B} BACK") : P("UP / DOWN: CHOOSE     ESC: BACK", "{DPAD} CHOOSE     {B} BACK"), 1); (void)dim;
}
static void openPage() { titlePage = 3; row = 0; }
static void pageKey(SDL_Keycode k) {
    auto blip = [] { tone(700, 0.08f, 0.3f, 2); };
    if (k == SDLK_UP) { row = (row + NROW - 1) % NROW; blip(); } if (k == SDLK_DOWN) { row = (row + 1) % NROW; blip(); }
    if (k == SDLK_ESCAPE || ((k == SDLK_RETURN || k == SDLK_SPACE) && row == NROW - 1)) { blip(); titlePage = 0; return; }
    if ((k == SDLK_RETURN || k == SDLK_SPACE) && row == 0) { tone(520, 0.12f, 0.4f, 2); tone(1040, 0.2f, 0.4f, 2, 0, 0.08f); titlePage = 0; begin(); }
}
static bool raceKey(SDL_Keycode k) {   // (input.h, at the wheel: true, it was ours)
    if (!lessonOn) return false;
    if (step_ == END) { if (k == SDLK_RETURN) { finish(true); return true; } if (k == SDLK_ESCAPE) { finish(false); return true; } return false; }
    if (k == SDLK_RETURN) { skip(); return true; } return false;
}
}
