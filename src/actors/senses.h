// senses.h - 6.7 what a bot or a Warden can see and hear (the user: "What can we do with bot AI and enemy AI": the bots saw all round them,
// and were deaf). Part of the one translation unit (docs/MODULES.md), in the middle of foot.h, which makes the noises.
//
// Seeing: a field of view about the way it faces, and only the near half of its reach at the edges; within three metres it knows
// you are there. (Whether a wall is in the way is canSee's business.) Hearing: every shot, footstep and blast is a noise with a reach; a
// suppressor cuts a shot's to a quarter, crouching a step's to almost nothing, a wall between them either's by nearly half.
#pragma once
namespace sense {
static float& VIEW = cv::f("bot_view", 200, 30, 360, "how wide bots and Wardens see, degrees (360: all round)"); static float& EARS = cv::f("bot_hearing", 1, 0, 5, "how well bots and Wardens hear (0: deaf)");
struct Noise { V3 p; float t = -99, r = 0; int who = -1; bool shot = false; };
static Noise ring[64]; static float shotT[NSLOT]; static int made = 0, heard = 0;   // (shotT: when each last fired, 6.8)
static int hidden = 0; static float marks[NSLOT] = {};   // (marks: how far through them each has listened)
static void reset() { for (Noise& n : ring) n = Noise(); for (float& m : marks) m = -99; for (float& s : shotT) s = -99; }
static void make(V3 p, float r, int who, bool shot) { Noise& n = ring[made++ & 63]; n.p = p; n.t = T; n.r = r; n.who = who; n.shot = shot; if (shot && who >= 0 && who < NSLOT) shotT[who] = T; }
static bool quiet(int who, float secs) { return who < 0 || who >= NSLOT || shotT[who] <= 0 || shotT[who] > T || T - shotT[who] > secs; }   // it has not fired for so long
static bool sees(V3 from, float yaw, V3 at, float reach) {   // is it where they are looking?
    const float dx = at.x - from.x, dz = at.z - from.z, d = sqrtf(dx * dx + dz * dz); if (d < 3) return true; if (VIEW >= 359) return true;
    const float off = fabsf(wrapPi(atan2f(dx, dz) - yaw)), half = VIEW * 0.5f * (float)M_PI / 180; return off < half * 0.6f || (off < half && d < reach * 0.5f); }
static bool hear(int id, V3 at, Noise& out, bool (*mine)(int, int)) {   // the nearest new noise it can hear, not its own nor its side's
    if (id < 0 || id >= NSLOT) return false; if (marks[id] > T) marks[id] = -99;   /* (a new race: the clock starts again) */ const float since = std::max(marks[id], T - 1.5f); marks[id] = T; float best = 1e9f; const Noise* b = nullptr;
    for (const Noise& n : ring) { if (n.t <= since || n.t > T || n.who == id || (mine && n.who >= 0 && mine(id, n.who))) continue; const float d = len(n.p - at), r = n.r * EARS; if (d >= r || d >= best) continue;
        if (d > r * 0.55f && !canSee(at + V3(0, 1.4f, 0), n.p + V3(0, 1.2f, 0), false)) continue; best = d; b = &n; }
    if (!b) return false; out = *b; heard++; return true; }
}   // namespace sense
