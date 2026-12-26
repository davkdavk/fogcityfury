#pragma once
// rigid.h - 6.7 rigid bodies, by Jolt Physics (the user: "Could we add physx or some other open source physics engine for
// bullet casings, and dirt etc", "Well if Jolt can do it, all good"). Only this small plain interface is seen by the game;
// Jolt itself (third_party/jolt, MIT) is compiled into a library with rigid.cpp and never included by game.cpp.
// PC only: without FCF_JOLT (Android, the web, the 360) every call does nothing and up() is false.
// Lengths are the game's metres; quaternions x y z w. What is made here is for show: it never moves the game's own things.
namespace rigid {
struct Pose { float p[3], q[4]; bool asleep; };
struct Knock { float p[3], speed; int id; };   // (something of ours met something, how hard, m/s)
#ifdef FCF_JOLT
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
