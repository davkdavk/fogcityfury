#pragma once
// rigid.h - 6.7 rigid bodies, by Jolt Physics (the user: "Could we add physx or some other open source physics engine for
// bullet casings, and dirt etc", "Well if Jolt can do it, all good"). Only this small plain interface is seen by the game;
// Jolt itself (third_party/jolt, MIT) is compiled into a library with rigid.cpp and never included by game.cpp.
// PC only: without FCF_JOLT (Android, the web, the 360) every call does nothing and up() is false.
// Lengths are the game's metres; quaternions x y z w. What is made here is for show: it never moves the game's own things.
#include <atomic>
#include <vector>
namespace rigid {
// 6.9.4 a whole fall worked out ahead of itself, on a thread of its own, in a world of its own; the game plays it back. Each piece hangs in the body
// of the building, which sinks and leans as one, until its foot comes to the crush line, or its own time: then it is loose
struct Chunk { std::vector<float> hull; float c[3], q[4], push[3], crush, loose; };   // (hull: points from its middle c; push: m/s as it goes; crush: how high over the ground it breaks away; loose: at that second in any case)
struct Fall { std::vector<float> ground, bed; int bedN = 0; float bedX = 0, bedZ = 0, bedStep = 1;   // (7.0.3 bed: the height of the earth itself, bedN x bedN from bedX, bedZ: nothing sinks into it, whatever lies on it)
    std::vector<Chunk> chunks; float pivot[3] = {}, lean[3] = {}, tilt = 0, air = 0.05f, height = 20, floor = 0; int frames = 0;   // (in: triangles; the axis it leans about, how far by the time it is down)
    std::vector<float> at; std::atomic<int> done{0}; std::atomic<bool> stop{false}; };   // (out: frames x chunks x 7, place and quaternion, 60 a second; done: how many are ready)
struct Pose { float p[3], q[4]; bool asleep; };
struct Knock { float p[3], speed; int id; };   // (something of ours met something, how hard, m/s)
#ifdef FCF_JOLT
void fall(Fall& f);                                               // (blocks: call it from a thread, after start())
bool start(int most);                                             // false: it could not (then nothing below does anything)
bool up();
void clear();                                                     // every body away
int ground(const float* xyz, int tris);                           // something fixed, nine floats a triangle, hit from both sides; -1: no
int cylinder(const float* p, const float* q, float r, float half, const float* v, const float* w, float bounce, float grip);
int box(const float* p, const float* q, const float* half, const float* v, const float* w, float bounce, float grip);
int walker(const float* p, float r, float half);                  // an upright capsule that shoves the rest: walk() says where it is each step
void walk(int id, const float* p, float dt);
// 6.9 a car: a box that shoves the rest, at p turned q each step. A limb of a body (ragdoll.h): group, its body's number (0..), its limbs
// numbered under 16; what is joined does not collide. A joint is gone with either of its limbs. hinge: from n1 (on a) to n2 (on b) about axis,
// lo to hi; ball: b's axis2 kept within swing of a's axis1, and its turn about itself within twist
int slab(const float* p, const float* q, const float* half);
void carry(int id, const float* p, const float* q, float dt);
int moving(const float* xyz, int n, const float* p);             // 6.9.3 a lift, a door: the hull of n points (from p), carry()d along; -1: no
int limb(const float* p, const float* q, float r, float half, const float* v, const float* w, int group, int sub);
bool hinge(int a, int b, const float* at, const float* axis, const float* n1, const float* n2, float lo, float hi);
bool ball(int a, int b, const float* at, const float* axis1, const float* axis2, float swing, float twist);
int gunBox(const float* p, const float* q, const float* half, const float* v, const float* w);   // (a dropped gun)
void rest(int id);                                                // to sleep where it is, till something moves it
void away(int id);
bool pose(int id, Pose& out);
void blast(const float* p, float reach, float speed);
void wake(const float* p, float reach);
void step(float dt);
int knocks(Knock* out, int most);                                 // since the last time it was asked
int count(bool awake);
#else
inline bool start(int) { return false; }
inline bool up() { return false; }
inline void clear() {}
inline int ground(const float*, int) { return -1; }
inline int cylinder(const float*, const float*, float, float, const float*, const float*, float, float) { return -1; }
inline int box(const float*, const float*, const float*, const float*, const float*, float, float) { return -1; }
inline int walker(const float*, float, float) { return -1; }
inline void walk(int, const float*, float) {}
inline int slab(const float*, const float*, const float*) { return -1; }
inline void fall(Fall&) {}
inline int moving(const float*, int, const float*) { return -1; }
inline void carry(int, const float*, const float*, float) {}
inline int limb(const float*, const float*, float, float, const float*, const float*, int, int) { return -1; }
inline bool hinge(int, int, const float*, const float*, const float*, const float*, float, float) { return false; }
inline bool ball(int, int, const float*, const float*, const float*, float, float) { return false; }
inline int gunBox(const float*, const float*, const float*, const float*, const float*) { return -1; }
inline void rest(int) {}
inline void away(int) {}
inline bool pose(int, Pose&) { return false; }
inline void blast(const float*, float, float) {}
inline void wake(const float*, float) {}
inline void step(float) {}
inline int knocks(Knock*, int) { return 0; }
inline int count(bool) { return 0; }
#endif
}
