// fighter.h - people on foot: the guns and the state of every fighter. (How they move, shoot and look is in foot.h;
// the showdown match itself is in showdown.h.) Included early by game.cpp so the menus and touch code can see who is on foot.
#pragma once

enum Gun { G_FISTS, G_PISTOL, G_RIFLE, G_SMG, G_SHOTGUN, G_LAUNCHER, G_SNIPER, NGUNS };   // (G_SNIPER 2.9.9.29: last, so the others keep their numbers)
// cd: seconds between shots. dmg: health per hit (per pellet). spread: radians, standing still. clip: rounds in one pick-up
// (0 = never runs out). keys: hidden keys found, over all levels, before you can use this gun: one key for the pistol,
// two for the rifle, and so on. With no keys at all you fight with your fists. carDmg: against a racer's car.
struct GunSpec { const char* name; float cd, dmg, range, spread; int pellets, clip, keys; float kick, carDmg; };
// 2.6 the feel of each gun: how much a shot opens the crosshair (bloom) and how fast it settles (per second); how far
// a shot throws the view up (radians, it drifts back) and sideways (alternating, so a burst wanders); full damage out
// to falloff metres, down to fallMin of it at the gun's range
struct GunFeel { float bloomAdd, bloomBack, climb, side, falloff, fallMin; };
static const GunFeel FEEL[NGUNS] = { { 0, 5, 0, 0, 99, 1 }, { 0.22f, 3.0f, 0.020f, 0.006f, 30, 0.7f }, { 0.12f, 2.6f, 0.014f, 0.007f, 70, 0.8f },   /* (2.9.9.30 the AK: each round climbs a little and wanders, so a long burst walks up) */
                                 { 0.10f, 2.6f, 0.012f, 0.009f, 18, 0.55f }, { 0.45f, 2.0f, 0.060f, 0.012f, 9, 0.35f }, { 0.3f, 2, 0.05f, 0, 99, 1 },
                                 { 0.60f, 1.5f, 0.090f, 0.004f, 240, 1.0f } };   // (2.9.9.29 the sniper: a big kick, full damage all the way)
static GunSpec GUNS[NGUNS] = {   // (6.6 not const: tune.h)
    { "FISTS",    0.45f,  14, 1.9f, 0,     1,  0,  0, 0.6f,   3 },
    { "PISTOL",   0.30f,  15, 60, 0.012f, 1,  0,  1, 0.5f,  34 },
    { "RIFLE",    0.10f,  12, 90, 0.006f, 1, 60,  2, 0.35f,  9 },   // 2.9.9.30 the AK: automatic, about 600 a minute; less a round (it was 30, every 0.42 s)
    { "SMG",      0.085f,  7, 50, 0.030f, 1, 45,  3, 0.3f,  12 },
    { "SHOTGUN",  0.85f,   9, 24, 0.075f, 8,  8,  4, 1.0f,  12 },
    { "ROCKET",   1.30f,  40, 90, 0.006f, 1,  2,  5, 1.2f, 110 },   // (3.9.6 a rocket launcher: the grenade launcher's blast, fired straight; it shares the car's rockets)
    { "SNIPER",   1.35f,  85, 240, 0.0012f, 1, 5,  7, 1.4f,  60 } };   // 2.9.9.29 a bolt-action sniper rifle with a strong scope: a body shot nearly kills, the head does   // a grenade launcher: anyone within GIB_R of the burst is killed outright; dmg is for those further out

// 2.7 handling: each gun's magazine (rounds in it; 0 = fists, nothing to load), how long a reload takes (a shotgun's is
// per shell: they go in one at a time and a shot stops it), and the swap: the gun in hand drops away and the next comes
// up. Only the raise holds the trigger back. A gun's rounds are ammo[g] in all (the magazine's included); mag[g] are loaded
struct GunMag { int size; float reload; bool shells; };
static const GunMag MAG[NGUNS] = { { 0, 0, false }, { 12, 0.85f, false }, { 30, 1.6f, false },   /* (2.9.9.30 the AK: a 30-round magazine) */ { 30, 1.30f, false }, { 6, 0.40f, true }, { 2, 1.55f, false }, { 5, 2.2f, false } };
static const float SWAP_DOWN = 0.08f, SWAP_UP = 0.17f, SWAP_LEN = SWAP_DOWN + SWAP_UP;
static const int NGSLOT = 6;   // weapon slots: keys 1-6 are the pistol (or fists, before the first key), rifle, SMG, shotgun, launcher, sniper (2.9.9.29)
// 2.7 rarity, for a gun lying on the ground: common to legendary (grey, green, blue, purple, gold). A better one hits a
// little harder, kicks about a little less and reloads a little quicker. Rolled from a hash of where it lies, so it is the
// same for every game (online too) and draws nothing from the race's random numbers
enum Rarity { R_COMMON, R_UNCOMMON, R_RARE, R_EPIC, R_LEGEND, NRAR };
struct RarSpec { const char* name; V3 col; float dmg, spread, reload; int odds; };   // odds: out of 100, cumulative
static const RarSpec RAR[NRAR] = { { "COMMON", V3(0.72f, 0.73f, 0.76f), 1.00f, 1.00f, 1.00f, 46 }, { "UNCOMMON", V3(0.35f, 0.95f, 0.40f), 1.06f, 0.93f, 0.95f, 72 },
                                   { "RARE", V3(0.30f, 0.62f, 1.00f), 1.12f, 0.86f, 0.90f, 88 }, { "EPIC", V3(0.76f, 0.38f, 1.00f), 1.18f, 0.80f, 0.85f, 96 },
                                   { "LEGENDARY", V3(1.00f, 0.78f, 0.18f), 1.25f, 0.72f, 0.78f, 100 } };
static int rarRoll(unsigned h) { h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15; h *= 0x846ca68bU; h ^= h >> 16; int r = (int)(h % 100); for (int k = 0; k < NRAR; k++) if (r < RAR[k].odds) return k; return R_COMMON; }

static const int NFIGHT = 5;                 // the top five of the race: you and four others (the showdown)
static const int NSLOT = 51;   // (5.4.2 the user: "increase bots to 50": you and 50 others; 24 before)                 // Pub Dick's BG: places for fighters: you and 24 others in the drop
// targets that are not fighters: your car, then the racer ai[k] (FT_AI + k); 100+ a rooftop mini Warden (jetdrop.h)
static const int FT_CAR = 60, FT_AI = FT_CAR + 1; static_assert(NSLOT <= FT_CAR, "fighter ids must stay under the car's");
static const float ROLL_LEN = 0.55f;         // a dodge roll, seconds
static const float SLIDE_LEN = 0.8f;         // 2.8 a slide, seconds
static const float GIB_R = 3.5f, BLAST_R = 7.5f;   // a grenade: kills outright within GIB_R metres, hurts out to BLAST_R
// what a fighter wants to do this step. mx, mz: where to run, in world axes (length up to 1)
namespace jet { static bool isRiding(); static bool gunOut(); }   // (3.6.10.33 jetski.h: sat on the jetski, and a gun out on it)
struct FootIn { float mx = 0, mz = 0; bool fire = false, sprint = false, roll = false, ads = false, jump = false, crouch = false, melee = false; };   // (5.2.1 melee: a punch with whatever gun is in hand)   // ads: aiming down the sights (you only). jump, crouch: held (2.8)
struct Fighter {
    // 5.6.0 (the user: "i want the chest to be transparent and beating heart. the heart needs to represent how active in combat
    // the character has been"; "headshots need to the head to sometimes blow off"): combat, 0 calm .. 1 in the thick of it
    // (each shot, hit and kill adds to it; it ebbs in half a minute), the heart's pace from it; headOff: the head blown off
    // by the killing headshot (the body kneels, then falls)
    float combat = 0; bool headOff = false;
    // 5.6.1 (the user: "Need armour pickups: Flak Jacket, boots, kevlar pants, helmet"). The flak jacket is armour as it
    // was, taking 70% of a body hit while it lasts. The helmet and the pants have points of their own: the helmet takes
    // most of a headshot and keeps the head on, the pants a quarter of a body hit. Boots: quicker on foot and in the shallows
    float helmet = 0, pants = 0; bool boots = false;
    // 5.7.0 (the user: "Can we do weapon attachments as well, like holographic scopes, IR scopes" and a suppressor): the
    // optic on your guns, 0 iron sights, 1 holographic, 2 infrared; the suppressor quiets them and keeps them off the map
    int meds = 0;   // 6.2.2 medkits carried
    uint8_t irOff = 0;   // 6.2.2 the guns whose scope you have turned its heat off on (a bit each)
    int optic = 0; bool suppressor = false; int bag = 0; bool goggles = false;   // (5.8.0 goggles: the IR goggles on, bag 8)
      // (5.7.1 attachments carried, on or off: 1 holo, 2 IR scope, 4 suppressor)
    int streak = 0, strikes = 0;   // (5.7.0 kills this life; airstrikes to call: one each fifth kill)
    float jetT = 0, jetCD = 0;   // a mini Warden's jetpack: seconds of burst left; seconds till it can fire again
    bool on = false, alive = true, bot = false, mini = false, riding = false, rideGun = false; float rideRoll = 0, ridePitch = 0, rideSteer = 0, rideBump = 0, rideAimRel = 0;   /* (3.6.10.33 rideGun: a gun out on the jetski, held one-handed or both down the sights; rideAimRel: where it points, from the way the ski faces) */   // (3.6.10.25 riding: sat astride the jetski, hands on its bars)   // mini: a mini Warden (free roam, minis.h)
    int id = 0, paint = 0, car = -1; const char* name = "";   // car: -1 the player's, else ai[car]
    V3 pos, vel; float yaw = 0, hp = 100, armour = 0, stamina = 1; int nades = 0;   // (nades: hand grenades, 2.9.9.29)
    int gun = G_PISTOL, ammo[NGUNS] = {}; float cd = 0;
    // 2.7: rounds loaded in each gun, and each gun's rarity (the best picked up); a reload under way (reloadT counts down
    // reloadLen: the whole of it, or one shell); a swap (swapT counts down from SWAP_LEN; prevGun is the one going away);
    // lastGun: the one before, for the quick toggle; gunCd: the wait left on each gun put away
    int mag[NGUNS] = { 0, MAG[G_PISTOL].size }, rar[NGUNS] = {}, prevGun = -1, lastGun = -1, reloads = 0; float reloadT = 0, reloadLen = 0, swapT = 0, gunCd[NGUNS] = {}, dip = 0;   // dip: how far the gun hand is down (reload), eased
    int target = -1;                         // 0..NFIGHT-1 another fighter, 8+k the racer ai[k], -1 nobody
    // motion and animation
    float rollT = 0, rollCD = 0, rollYaw = 0, hurtT = 0, kick = 0, aim = 0, aimHold = 0, stride = 0, moveAng = 0, run = 0, deadT = 0, cheer = 0, stepPh = 0, stepSndT = -9;   // (stepSndT: 5.0.7 its last footstep sound)
    // 3.6.10.64 the feel: yawV the body's turning speed (turns ease in and out), bank its lean into a turn, stepOff how far the drawn body
    // is still below (or above) a kerb it has just stepped up (or down), accF its forward acceleration (leaning into a start, back from a
    // stop), plantT a hard reversal's plant, idleT how long it has stood still
    float yawV = 0, bank = 0, stepOff = 0, accF = 0, plantT = 0, idleT = 0;
    bool prevRoll = false, sprinting = false, winded = false;   // winded: ran the stamina dry; no sprinting until some of it is back
    // 2.8 moving: in the air (and for how long), crouched (crouchK eases 0..1 for the body and the hitbox), a slide (slideT left, along
    // slideDir at slideV), a mantle (mantleT 0..1 from mantleA up onto mantleB), the dip on landing; the buttons' last state and a jump
    // pressed a moment early (jumpBuf) or just after stepping off an edge (coyote) still counts
    int ladDir = 0;   // (3.9.15 a bot on a ladder: up 1, down -1, for the whole climb)
    float meleeT = 0; uint8_t punchN = 0; bool prevMelee = false;   // (5.2.1 a quick punch with a gun in hand: seconds of it left, the gun lowered; punches thrown, jab or cross by turns)
    int aimAt = -1; float aimT = 0;   // (5.1.7 who its aim is on, and for how long: a bot's aim settles)
    bool qLadder = false;   // (5.1.7 on a Quake 2 level's ladder: the climbing pose, no gun in hand)
    bool under = false; float breath = 1, drownT = 0, swimPitch = 0, strokePh = 0, swimT = 0, waterTop = 0;   // (5.4.0 swimming: under the surface; breath left 0..1; seconds to the next drowning hurt; the body's tilt diving; the strokes' phase; seconds in the water; the water's surface)
    int ladder = -1; float ladderCD = 0, climbPh = 0, climbV = 0; bool swim = false;   // (swim: 3.9.10 in a Quake 2 level's deep water)   // (3.9.4 on a ladder: which; a moment before another; how far climbed, and how fast)
    bool air = false, crouch = false, prevJump = false, prevCrouch = false; float airT = 0, crouchK = 0, slideT = 0, slideV = 0, slideK = 0, mantleT = -1, mantleLen = 0.3f, landK = 0, jumpBuf = 0, coyote = 0, aimPitch = 0;
    V3 slideDir, mantleA, mantleB;
    // bot brain
    float strafe = 1, strafeT = 0, reactT = 0, burstT = 0, stuckT = 0, sideT = 0, hitByT = 99; int hitBy = -1, lastTgt = -1; V3 lastPos;
    bool flinched = false, wantMove = false; float ringT = 0;   // ringT: time spent outside the ring since it last burned them
    // score
    int kills = 0, shots = 0, hits = 0, place = 0, heads = 0;   // heads: headshots landed
    float bloom = 0, sinceShot = 9;   // 2.6 (sinceShot: seconds since it last fired; the bloom only settles once it stops): how far the crosshair has opened from firing fast (0 settled .. 1 wide): the spread grows with it
    // online: remote if somebody else's game simulates this fighter. Health belongs to the victim's game: ours only reports what it dealt
    bool remote = false; float dealtTo[NSLOT] = {}; uint16_t claim = 0; size_t pathI = 0;   // dealtTo[i]: the damage this (locally run) fighter has done to remote fighter i so far; claim: the pick-ups it stands on
    // the showdown, before the fight: the car has reached the ring; where along the track a bot's car is to stop
    float burnT = -1; int burnBy = -1; uint8_t burnC = 0;   // 6.2 laser.h: its chest alight, for how long (-1: not); who lit it; the colour
    bool gibbed = false;   // blown apart by a grenade: there is no body left to draw
    bool arrived = false, leftRoad = false; V3 park, drvAim; float stopS = 0, lockT = 0, drvT = 0;   // (a bot: leftRoad once it has turned off the road for the ring; park: where its car is to stop)   // lockT: seconds until "you cannot use that yet" may be said again
};
static Fighter fighters[NSLOT]; static Fighter& me = fighters[0];   // fighters[0] is always the player
// Pub Dick's BG (br.h): the battle royale. hidden: still in the plane (not drawn, not a target); air: in the plane,
// falling or under the canopy (br.h moves them, not stepFighter); killed: the kill feed and the placing
namespace br { static bool on = false; static bool hidden(int i); static bool air(int i); static void killed(int victim, int by); static bool over(); static FootIn think(Fighter& f, float dt);
               static void stepAir(Fighter& f, const FootIn& in, float dt); static bool maybeChute(Fighter& f, const FootIn& in); static bool net = false; static void netStepRemote(Fighter& f, float dt); static void netClaim(int i, int crate);
               static bool driving(int i); static bool inVehicle(int i); static bool vehToggle(); static bool vehActed = false;
               static void shotCar(V3 at, float dmg, int by); static void blastCars(V3 p, int by); static void carKnock(float d);   /* (6.2 brcars.h) */
               static bool ally(int a, int b); }   // (5.0 domination: the same side)   // (driving: in a car; inVehicle: a car or a jetski)
// your attributes, from the levels earned in free roam (minis.h sets them every frame; online they stay at these)
static float footMaxHp = 100, footLungs = 4.5f, footAimMul = 1, footStartArmour = 0, footDmgMul = 1, carArmourMul = 1, nitroMul = 1;
static void netRoamHit(int slot, int kind, float dmg);   // (netroam.h) our punch or bumper on a mini Warden another game runs
static bool roamCarTarget = false, meleeHit = false, ramHit = false;
static int shotGun = -1;
static float jetBestSaved = 0;   // 3.6.10.25 the jetski course's best time (jetski.h course::best)
static int roamFlowersEver = 0;   // 3.6.10.25 every flower picked up (the levels count these): roamFlowers is what you have, and it is spent on ramps
static int roamFlowers =
        0; // shotGun: the gun whose bullet is landing (shootLine), -1 none.   // meleeHit, ramHit: the damage being dealt is a punch / a car running someone down (a mini Warden takes only those)   // roamFlowers: free roam flowers picked up (saved with the settings)   // free roam: the mini Wardens shoot at your car (target 7)

// the showdown: the drive from the finish line to the ring, the countdown once all three are in it, the fight, the winner
enum ShdPhase { SH_OFF, SH_DRIVE, SH_PREP, SH_FIGHT, SH_OVER };
static ShdPhase shdPhase = SH_OFF; static bool shdCut = false;       // shdCut: the site is chosen and the ring is up (true for the whole showdown)
// netShd: the server is running the showdown (netshd.h). shdSpectate: we did not make the top five and are watching (then
// fighters[0] is not us but the best-placed fighter);
// carHidden: our own car is off the road (a spectator's)
static bool netShd = false, shdSpectate = false, carHidden = false;
static int shdWatch = 0;                                              // watching: the fighter the camera is on
static bool mine(const Fighter& f) { return &f == &fighters[0] && !shdSpectate; }   // is this the fighter the person at the controls is playing?
static bool footView() { return shdSpectate ? fighters[shdWatch].on : fighters[0].on; }   // is the view on somebody on foot (and not from a car)?

// the camera on foot (kept in the simulation, not the renderer: running is relative to it)
static const float FOOT_PITCH_UP = -1.45f;   // 2.9.9.28 on foot you can look up to about 83 degrees (it was 60 with a mouse, 9 with a stick)
static float footYaw = 0, footPitch = 0.20f, footMouseX = 0, footMouseY = 0; static bool footMouseFire = false;
// Aiming down the sights (2.4: the right mouse button, the left trigger): the camera comes in over the shoulder and
// zooms, you face where it looks and strafe, and a shot goes exactly to the middle of the screen (footAimPt: what the
// view's centre line meets), high or low: rooftops too. footAdsK: how far in it is (for the camera and the HUD)
static bool touchAds = false;   // 2.9.9.29 the AIM touch button: aiming down the sights, toggled
static bool footMouseAds = false, footAdsNow = false, footAimHot = false; static V3 footAimPt; static float footAdsK = 0;
static bool cliHip = false, cliOnFoot = false, cliAds = false, cliAim = false, cliAimMini = false, cliAimDol = false, cliAimHead = false, cliAimCactus = false; static V3 cliAimAt;   // tests: --onfoot, --ads, --aimat X Y Z
// a thumb-stick drawn where the left thumb lands (touch screens)
static struct TouchStick { bool on = false; SDL_FingerID id = 0; float ox = 0, oy = 0, x = 0, y = 0; } tstick;
// 2.9.1 on a touch screen, a finger on the open right of the screen is the crosshair and the trigger: the shot goes where it is
static struct TouchAim { bool on = false; SDL_FingerID id = 0; float x = 0, y = 0; } taim; static bool footTouchAim = false, touchGunMenu = false; static int touchAimShots = 0;
