// camera_state.h - free roam, the camera, your keys and best laps, the online race
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
static int cliCampD = -1, cliCampE = 0;   // (3.6.10.40 --camp D E)
static V3 g_zoneEye(0, 0, 0); static bool g_zoneEyeSet = false;   // (4.5 the view's own camera, for the rooms lit round it: scene.h)
static V3 camHop;   // 6.5 you were moved with the camera noticing nothing (complex.h): what it remembers is moved too
static bool exploreMode = false, timeUp = false, chromeUnlocked = false, quit = false, debugTop = false, autoDrive = false, hideUI = false;
static float rpm = 0, camYaw = 0, topH = 900; static V3 camPos, camTgt; static float camFovNow = 62, camAspNow = 16.0f / 9; static bool camInit = false, fixedCam = false;
static unsigned keysGot[MAXT] = {}; static float bestLap[MAXT] = {};
static plat::Pad* pad = nullptr;
static bool netRace = false; static int raceLaps = LAPS; static M4 lastVP;   // online race in progress; laps this race; last view-projection (name tags)
static void champRaceEnd(); static void champShowdownEnd(); static void champBegin(); static void champAdvance(bool quit); static void champBar(); static void champDraw();
static void netHitMe(); static void netHitBot(int id); static void remoteWreck(const Car& c);   // called by the net client: a rocket hit us / another player blew up
