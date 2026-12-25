// q2tele.h - 6.5 a Quake 2 level's teleporters (misc_teleporter to its misc_teleporter_dest), for spirit2dm1's and any other's:
// step on a pad and you are at its other end, facing the way it says, whoever you are, in the gauntlet or in the base. A
// second's wait before it takes the same one again. Part of the one translation unit, after q2water.h.
#pragma once
namespace q2tele {
struct Pad { V3 at, to; float yaw = 0; }; static std::vector<Pad> pads; static unsigned gen = ~0u; static float wait[NSLOT] = {}; static int went = 0;
static void find() {
    gen = q2::mapGen; pads.clear(); auto org = [](const auto& e, V3& p) { float o[3] = {}; if (sscanf(q2::str(e, "origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]) != 3) return false; p = q2::toWorld(o); return true; };
    for (const auto& e : q2::mapEnts) { if (q2::str(e, "classname") != "misc_teleporter") continue; Pad d; if (!org(e, d.at)) continue; const std::string t = q2::str(e, "target");
        for (const auto& g : q2::mapEnts) if (!t.empty() && q2::str(g, "targetname") == t && org(g, d.to)) { const float f = W.ctFloor(d.to.x, d.to.z, d.to.y + 0.5f), h = W.ctFloor(d.at.x, d.at.z, d.at.y + 0.5f); if (f < d.to.y - 4 || h < d.at.y - 4) break; d.to.y = f + 0.02f; d.at.y = h; const float a = q2::num(g, "angle", 0) * 0.0174533f; d.yaw = atan2f(cosf(a), -sinf(a)); pads.push_back(d); break; } } }
static void step(float dt) {
    if (!q2::loaded) return; if (gen != q2::mapGen) find(); if (pads.empty()) return;
    for (int i = 0; i < NSLOT; i++) { Fighter& f = fighters[i]; wait[i] = std::max(0.0f, wait[i] - dt); if (!f.on || !f.alive || f.remote || wait[i] > 0 || !q2Deep(f.pos)) continue;
        for (const Pad& d : pads) { if (flatDist(f.pos, d.at) > 0.85f || fabsf(f.pos.y - d.at.y) > 1.2f) continue; wait[i] = 1.0f; went++; const V3 from = f.pos; f.pos = f.lastPos = d.to; f.vel = V3(); f.yaw = d.yaw; f.air = false; f.mantleT = -1;
            for (const V3& p : { from, d.to }) { sfx(p, 300, 0.35f, 0.6f, 2, 900); if (!g_noGL) for (int k = 0; k < 40; k++) { const float a = k * 0.7f; spawn(p + V3(sinf(a) * 0.5f, k * 0.05f, cosf(a) * 0.5f), V3(sinf(a) * 1.5f, 2.5f, cosf(a) * 1.5f), 0.6f, 0.07f, 0, V3(0.5f, 1.8f, 3.5f), 1, 1, 0); } }
            if (i == 0) { footYaw = d.yaw; camInit = false; } break; } }
    if (g_noGL || !q2Deep(camPos)) return;
    for (const Pad& d : pads) if (len(d.at - camPos) < 45) for (int k = 0; k < 2; k++) if (grng.f() < dt * 45) { const float a = grng.r(0, 6.2832f); spawn(d.at + V3(sinf(a) * 0.75f, 0.1f, cosf(a) * 0.75f), V3(0, grng.r(1.0f, 2.2f), 0), 1.1f, 0.06f, 0, V3(0.4f, 1.5f, 3.0f), 1, 1, 0); } }   // (its pad: a ring of sparks rising)
}   // namespace q2tele
