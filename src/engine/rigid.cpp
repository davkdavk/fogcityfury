// rigid.cpp - 6.7 the game's side of Jolt Physics (rigid.h says what for). Compiled with Jolt into one library (Makefile,
// JOLT_LIB), not part of game.cpp. Jolt is made for things of 0.1 m and up (its collision slop is 2 cm, more than a bullet case is thick),
// so its world is SC times the game's: lengths, speeds and gravity alike, which looks the same.
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <memory>
#include <vector>
#include "rigid.h"
using namespace JPH;
namespace rigid {
static constexpr float SC = 10.0f;
static constexpr ObjectLayer L_WORLD = 0, L_BITS = 1, L_WALK = 2;
struct Broad final : BroadPhaseLayerInterface {
    uint GetNumBroadPhaseLayers() const override { return 2; }
    BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer l) const override { return BroadPhaseLayer((BroadPhaseLayer::Type)(l == L_WORLD ? 0 : 1)); }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* GetBroadPhaseLayerName(BroadPhaseLayer) const override { return ""; }
#endif
};
struct VsBroad final : ObjectVsBroadPhaseLayerFilter { bool ShouldCollide(ObjectLayer a, BroadPhaseLayer b) const override { return a == L_BITS || (a == L_WALK && (BroadPhaseLayer::Type)b == 1); } };
struct Pairs final : ObjectLayerPairFilter { bool ShouldCollide(ObjectLayer a, ObjectLayer b) const override { return a == L_BITS || b == L_BITS; } };
struct Hear final : ContactListener {
    std::vector<Knock> heard;
    void OnContactAdded(const Body& a, const Body& b, const ContactManifold& m, ContactSettings&) override {
        const float s = std::abs((a.GetLinearVelocity() - b.GetLinearVelocity()).Dot(m.mWorldSpaceNormal)) / SC; if (s < 0.6f || heard.size() > 200) return;
        const RVec3 p = m.GetWorldSpaceContactPointOn1(0); const Body& o = a.GetObjectLayer() == L_BITS ? a : b; heard.push_back({ { (float)p.GetX() / SC, (float)p.GetY() / SC, (float)p.GetZ() / SC }, s, (int)o.GetID().GetIndex() });
    }
};
struct World {
    Broad broad; VsBroad vs; Pairs pairs; Hear hear; TempAllocatorImpl temp{ 8 * 1024 * 1024 }; JobSystemSingleThreaded jobs{ cMaxPhysicsJobs }; PhysicsSystem sys; std::vector<BodyID> ids; float owed = 0;   // (ids: by our number)
    std::vector<int> spare; std::vector<int> ofIndex;
};
static std::unique_ptr<World> W; static bool tried = false;
static Vec3 v3(const float* p) { return Vec3(p[0], p[1], p[2]) * SC; }
static Quat q4(const float* q) { return q ? Quat(q[0], q[1], q[2], q[3]).Normalized() : Quat::sIdentity(); }
static int keep(BodyID id) {
    if (id.IsInvalid()) return -1; int k; if (!W->spare.empty()) { k = W->spare.back(); W->spare.pop_back(); W->ids[k] = id; } else { k = (int)W->ids.size(); W->ids.push_back(id); }
    if (id.GetIndex() >= W->ofIndex.size()) W->ofIndex.resize(id.GetIndex() + 1, -1); W->ofIndex[id.GetIndex()] = k; return k;
}
bool start(int most) {
    if (tried) return W != nullptr; tried = true; RegisterDefaultAllocator(); Factory::sInstance = new Factory(); RegisterTypes();
    W = std::make_unique<World>(); W->sys.Init((uint)most, 0, (uint)most * 4, (uint)most * 4, W->broad, W->vs, W->pairs); W->sys.SetGravity(Vec3(0, -9.81f * SC, 0)); W->sys.SetContactListener(&W->hear);
    PhysicsSettings s = W->sys.GetPhysicsSettings(); s.mTimeBeforeSleep = 0.35f; s.mPointVelocitySleepThreshold = 0.06f * SC; s.mMinVelocityForRestitution = 0.25f * SC; W->sys.SetPhysicsSettings(s); return true;
}
bool up() { return W != nullptr; }
void clear() { if (!W) return; for (int k = 0; k < (int)W->ids.size(); k++) away(k); W->ids.clear(); W->spare.clear(); W->hear.heard.clear(); }
int ground(const float* f, int n) {
    if (!W || n <= 0) return -1; TriangleList t; t.reserve((size_t)n * 2);
    for (int i = 0; i < n; i++, f += 9) { const Vec3 a = v3(f), b = v3(f + 3), c = v3(f + 6); if ((b - a).Cross(c - a).LengthSq() < 1e-6f) continue; t.push_back(Triangle(a, b, c)); t.push_back(Triangle(a, c, b)); }   // (Jolt lets things through a triangle's back, and the game's face either way)
    if (t.empty()) return -1; const Vec3 o((t[0].mV[0].x), (t[0].mV[0].y), (t[0].mV[0].z)); for (Triangle& q : t) for (Float3& v : q.mV) { v.x -= o.GetX(); v.y -= o.GetY(); v.z -= o.GetZ(); }
    MeshShapeSettings ms(t); ms.mActiveEdgeCosThresholdAngle = 0.99f; const auto r = ms.Create(); if (r.HasError()) return -1;
    BodyCreationSettings b(r.Get(), RVec3(o), Quat::sIdentity(), EMotionType::Static, L_WORLD); b.mFriction = 0.7f; b.mRestitution = 0.5f;
    return keep(W->sys.GetBodyInterface().CreateAndAddBody(b, EActivation::DontActivate));
}
static int bit(const ShapeRefC& s, const float* p, const float* q, const float* v, const float* w, float bounce, float grip) {
    BodyCreationSettings b(s, RVec3(v3(p)), q4(q), EMotionType::Dynamic, L_BITS); b.mLinearVelocity = v3(v); b.mAngularVelocity = Vec3(w[0], w[1], w[2]); b.mRestitution = bounce; b.mFriction = grip; b.mAngularDamping = 1.4f; b.mLinearDamping = 0.02f;
    b.mMaxLinearVelocity = 60 * SC; b.mMotionQuality = EMotionQuality::LinearCast; b.mEnhancedInternalEdgeRemoval = true; return keep(W->sys.GetBodyInterface().CreateAndAddBody(b, EActivation::Activate));
}
int cylinder(const float* p, const float* q, float r, float half, const float* v, const float* w, float bounce, float grip) {
    if (!W) return -1; static std::vector<std::pair<std::pair<float, float>, ShapeRefC>> made;   // (a gun's cases are all alike: one shape)
    for (auto& m : made) if (m.first.first == r && m.first.second == half) return bit(m.second, p, q, v, w, bounce, grip);
    ShapeRefC s = new CylinderShape(half * SC, r * SC, std::min(r, half) * SC * 0.2f); made.push_back({ { r, half }, s }); return bit(s, p, q, v, w, bounce, grip);
}
int box(const float* p, const float* q, const float* h, const float* v, const float* w, float bounce, float grip) {
    if (!W) return -1; const Vec3 e = v3(h); return bit(new BoxShape(e, std::min(e.GetX(), std::min(e.GetY(), e.GetZ())) * 0.2f), p, q, v, w, bounce, grip);
}
int walker(const float* p, float r, float half) {
    if (!W) return -1; BodyCreationSettings b(new CapsuleShape(half * SC, r * SC), RVec3(v3(p)), Quat::sIdentity(), EMotionType::Kinematic, L_WALK); b.mFriction = 0.4f; return keep(W->sys.GetBodyInterface().CreateAndAddBody(b, EActivation::Activate));
}
static bool ok(int k) { return W && k >= 0 && k < (int)W->ids.size() && !W->ids[k].IsInvalid(); }
void walk(int k, const float* p, float dt) {
    if (!ok(k) || dt <= 0) return; BodyInterface& B = W->sys.GetBodyInterfaceNoLock(); const RVec3 to(v3(p)); if ((to - B.GetPosition(W->ids[k])).LengthSq() > 9 * SC * SC) B.SetPositionAndRotation(W->ids[k], to, Quat::sIdentity(), EActivation::Activate); else B.MoveKinematic(W->ids[k], to, Quat::sIdentity(), dt);
}
void away(int k) { if (!ok(k)) return; BodyInterface& B = W->sys.GetBodyInterface(); const uint i = W->ids[k].GetIndex(); if (i < W->ofIndex.size()) W->ofIndex[i] = -1; B.RemoveBody(W->ids[k]); B.DestroyBody(W->ids[k]); W->ids[k] = BodyID(); W->spare.push_back(k); }
bool pose(int k, Pose& o) {
    if (!ok(k)) return false; const BodyInterface& B = W->sys.GetBodyInterfaceNoLock(); RVec3 p; Quat q; B.GetPositionAndRotation(W->ids[k], p, q);
    o.p[0] = (float)p.GetX() / SC; o.p[1] = (float)p.GetY() / SC; o.p[2] = (float)p.GetZ() / SC; o.q[0] = q.GetX(); o.q[1] = q.GetY(); o.q[2] = q.GetZ(); o.q[3] = q.GetW(); o.asleep = !B.IsActive(W->ids[k]); return true;
}
template <class Fn> static void within(const float* p, float reach, Fn fn) {
    if (!W) return; BodyInterface& B = W->sys.GetBodyInterface(); const Vec3 c = v3(p);
    for (const BodyID& id : W->ids) { if (id.IsInvalid() || B.GetObjectLayer(id) != L_BITS) continue; const Vec3 d = Vec3(B.GetPosition(id)) - c; const float L = d.Length() / SC; if (L < reach) fn(B, id, d, L); }
}
void blast(const float* p, float reach, float speed) {
    within(p, reach, [&](BodyInterface& B, BodyID id, Vec3 d, float L) { const float k = 1 - L / reach; const Vec3 n = d.LengthSq() > 1e-4f ? d.Normalized() : Vec3::sAxisY(); B.AddLinearVelocity(id, (n + Vec3(0, 0.6f, 0)) * (speed * k * SC)); B.ActivateBody(id); });
}
void wake(const float* p, float reach) { within(p, reach, [&](BodyInterface& B, BodyID id, Vec3, float) { B.ActivateBody(id); }); }
void step(float dt) {
    if (!W || dt <= 0) return; W->owed = std::min(W->owed + dt, 0.05f); const float H = 1 / 90.0f; int n = 0; while (W->owed >= H && n < 5) { W->sys.Update(H, 1, &W->temp, &W->jobs); W->owed -= H; n++; }
}
int knocks(Knock* o, int most) {
    if (!W) return 0; int n = 0; for (Knock k : W->hear.heard) { if (n >= most) break; k.id = k.id < (int)W->ofIndex.size() ? W->ofIndex[k.id] : -1; o[n++] = k; } W->hear.heard.clear(); return n;
}
int count(bool awake) { return !W ? 0 : awake ? (int)W->sys.GetNumActiveBodies(EBodyType::RigidBody) : (int)(W->ids.size() - W->spare.size()); }
}
