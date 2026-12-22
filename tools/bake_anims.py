#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bake Quaternius' Universal Animation Library (CC0) into src/data/anim_ual.h.

The game's people on foot are drawn as one skinned body moved by real animation clips (3.9.0, the user: "i just feel
like our movement is from 1998"). This reads the library's glTF file (the Pro pack's
Unreal-Godot/UAL1.glb, CC0 1.0 by Quaternius: quaternius.com; the Standard pack's UAL1_Standard.glb lacks the eight-way
clips) and writes a C++ header with:

  - the skeleton, cut down to the 23 bones the game moves (the fingers and leaf bones folded into their hand or foot),
    each bone's parent, its rest place and its inverse bind matrix;
  - the mannequin's mesh: positions, normals, which of the two materials (the body or the joints), and up to four
    bones and weights a vertex;
  - the clips the game uses, sampled at 30 frames a second: each bone's rotation (quaternions, 16-bit), and the root's
    and the pelvis's place.

Run it once after changing the clip list (it needs only Python 3 and numpy):

    python3 tools/bake_anims.py path/to/UAL1.glb > src/data/anim_ual.h

The .glb stays out of the repository; the header is all the game needs.
"""
import json, struct, sys
import numpy as np

KEEP = ["root", "pelvis", "spine_01", "spine_02", "spine_03", "neck_01", "Head",
        "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r",
        "thigh_l", "calf_l", "foot_l", "ball_l", "thigh_r", "calf_r", "foot_r", "ball_r"]
CLIPS = ["Idle_Loop", "Walk_Loop", "Jog_Fwd_Loop", "Sprint_Loop", "Crouch_Idle_Loop", "Crouch_Fwd_Loop",
         "Jump_Start", "Jump_Loop", "Jump_Land", "Roll", "Pistol_Idle_Loop", "Pistol_Aim_Neutral", "Pistol_Aim_Up",
         "Pistol_Aim_Down", "Pistol_Shoot", "Pistol_Reload", "Punch_Jab", "Punch_Cross", "Hit_Chest", "Death01",
         "Swim_Fwd_Loop", "Swim_Idle_Loop", "Driving_Loop", "Sitting_Idle_Loop", "Dance_Loop",
         # 3.9.3 the Pro pack (the user's, CC0): the jog and the crouched walk in eight directions, more hits, a second fall
         "Jog_Fwd_L_Loop", "Jog_Left_Loop", "Jog_Bwd_L_Loop", "Jog_Bwd_Loop", "Jog_Bwd_R_Loop", "Jog_Right_Loop", "Jog_Fwd_R_Loop",
         "Crouch_Fwd_L_Loop", "Crouch_Left_Loop", "Crouch_Bwd_L_Loop", "Crouch_Bwd_Loop", "Crouch_Bwd_R_Loop", "Crouch_Right_Loop", "Crouch_Fwd_R_Loop",
         "Death02", "Hit_Head", "Hit_Stomach", "Hit_Shoulder_L", "Hit_Shoulder_R",
         # 3.9.4 ladders
         "Climb_Idle_Loop", "Climb_Up_Loop", "Climb_Down_Loop"]
FPS = 30.0

def load(path):
    d = open(path, "rb").read()
    n = struct.unpack("<I", d[12:16])[0]; j = json.loads(d[20:20 + n])
    off = 20 + n; bl = struct.unpack("<I", d[off:off + 4])[0]; binb = d[off + 8:off + 8 + bl]
    return j, binb

CT = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
NC = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}

def acc(j, binb, i):
    a = j["accessors"][i]; bv = j["bufferViews"][a["bufferView"]]
    dt = np.dtype(CT[a["componentType"]]); nc = NC[a["type"]]; cnt = a["count"]
    start = bv.get("byteOffset", 0) + a.get("byteOffset", 0); stride = bv.get("byteStride", 0) or dt.itemsize * nc
    raw = np.frombuffer(binb, dtype=np.uint8, count=stride * (cnt - 1) + dt.itemsize * nc, offset=start)
    out = np.empty((cnt, nc), dtype=dt)
    for k in range(cnt):
        out[k] = np.frombuffer(raw[k * stride:k * stride + dt.itemsize * nc].tobytes(), dtype=dt)
    if a.get("normalized") and dt != np.float32:
        out = out.astype(np.float32) / float(np.iinfo(dt).max)
    return out

def qmul(a, b):
    ax, ay, az, aw = a; bx, by, bz, bw = b
    return np.array([aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
                     aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz])

def qmat(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])

def trs(t, r, s=(1, 1, 1)):
    m = np.eye(4); m[:3, :3] = qmat(r) * np.array(s)[None, :]; m[:3, 3] = t; return m

def mat_quat(m):
    m = m[:3, :3] / np.linalg.norm(m[:3, :3], axis=0)[None, :]
    tr = m[0, 0] + m[1, 1] + m[2, 2]
    if tr > 0:
        s = np.sqrt(tr + 1) * 2; return np.array([(m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s, 0.25 * s])
    if m[0, 0] > m[1, 1] and m[0, 0] > m[2, 2]:
        s = np.sqrt(1 + m[0, 0] - m[1, 1] - m[2, 2]) * 2; return np.array([0.25 * s, (m[0, 1] + m[1, 0]) / s, (m[0, 2] + m[2, 0]) / s, (m[2, 1] - m[1, 2]) / s])
    if m[1, 1] > m[2, 2]:
        s = np.sqrt(1 + m[1, 1] - m[0, 0] - m[2, 2]) * 2; return np.array([(m[0, 1] + m[1, 0]) / s, 0.25 * s, (m[1, 2] + m[2, 1]) / s, (m[0, 2] - m[2, 0]) / s])
    s = np.sqrt(1 + m[2, 2] - m[0, 0] - m[1, 1]) * 2; return np.array([(m[0, 2] + m[2, 0]) / s, (m[1, 2] + m[2, 1]) / s, 0.25 * s, (m[1, 0] - m[0, 1]) / s])

# 3.9.4 (the user: proper weapon handling). The mannequin's hands are open and flat; the game holds guns, so the
# fingers are bent once here, in the bind pose, round a grip about 4 cm across: each finger's three joints curled toward
# the palm (about the hand's own across-the-knuckles axis, its z), the thumb brought round under them. Each vertex moves
# as the bones it is weighted to move it, so the skin bends at the knuckles
CURL = {"index": (50, 60, 40), "middle": (55, 62, 42), "ring": (58, 64, 42), "pinky": (62, 66, 44)}
def rotm(axis, deg):
    a = np.radians(deg); axis = axis / np.linalg.norm(axis); x, y, z = axis; c, s_ = np.cos(a), np.sin(a); C = 1 - c
    return np.array([[c + x * x * C, x * y * C - z * s_, x * z * C + y * s_], [y * x * C + z * s_, c + y * y * C, y * z * C - x * s_], [z * x * C - y * s_, z * y * C + x * s_, c + z * z * C]])
def curl(pos, nrm, jo, we, joints, name, ibm):
    bindG = {name[n]: np.linalg.inv(ibm[k]) for k, n in enumerate(joints)}
    jpos = {nm: m[:3, 3] for nm, m in bindG.items()}
    moves = {}   # joint name -> list of (pivot, R) from the tip inward
    for side in ("l", "r"):
        H = bindG["hand_" + side][:3, :3]; zax = H @ np.array([0, 0, 1.0]); yax = H @ np.array([0, 1.0, 0])
        sgn = 1.0 if side == "r" else -1.0   # (the hands' frames are mirrors: the same turn curls the left hand's fingers back)
        for f, angs in CURL.items():
            chain = ["%s_0%d_%s" % (f, i, side) for i in (1, 2, 3)]
            for i, jn in enumerate(chain):
                moves[jn] = [(jpos[chain[q]], rotm(zax, sgn * angs[q])) for q in range(i, -1, -1)]
        th = ["thumb_0%d_%s" % (i, side) for i in (1, 2, 3)]; tang = [(yax, -35 if side == "r" else 35), (zax, 30 * sgn), (zax, 25 * sgn)]
        for i, jn in enumerate(th):
            moves[jn] = [(jpos[th[q]], rotm(tang[q][0], tang[q][1])) for q in range(i, -1, -1)]
    out, outn = pos.copy(), nrm.copy()
    for v in range(len(pos)):
        P = np.zeros(3); Nn = np.zeros(3); wsum = 0
        for k in range(4):
            w = we[v, k]
            if w <= 0: continue
            nm = name[joints[jo[v, k]]]; p = pos[v].copy(); n_ = nrm[v].copy()
            for pv, R in moves.get(nm, []): p = R @ (p - pv) + pv; n_ = R @ n_
            P += w * p; Nn += w * n_; wsum += w
        if wsum > 0: out[v] = P / wsum; outn[v] = Nn / (np.linalg.norm(Nn) or 1)
    return out, outn

def main():
    j, binb = load(sys.argv[1])
    nodes = j["nodes"]; skin = j["skins"][0]; joints = skin["joints"]
    parent = {}
    for i, nd in enumerate(nodes):
        for c in nd.get("children", []): parent[c] = i
    name = [nd.get("name", "") for nd in nodes]
    rest = {i: (np.array(nd.get("translation", [0, 0, 0]), float), np.array(nd.get("rotation", [0, 0, 0, 1]), float), np.array(nd.get("scale", [1, 1, 1]), float)) for i, nd in enumerate(nodes)}
    ibm = acc(j, binb, skin["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1)   # (glTF matrices are column-major)
    jidx = {name[n]: k for k, n in enumerate(joints)}
    keepN = [joints[jidx[b]] for b in KEEP]
    # the root's ancestors (the armature): folded into the root's own local transform
    anc = np.eye(4); p = parent.get(keepN[0])
    chain = []
    while p is not None: chain.append(p); p = parent.get(p)
    for p in reversed(chain): anc = anc @ trs(*rest[p])
    kparent = []
    for b in KEEP:
        n = joints[jidx[b]]; p = parent.get(n)
        kparent.append(KEEP.index(name[p]) if p is not None and name[p] in KEEP else -1)
    # each skin joint -> the kept bone it moves with (itself, or its nearest kept ancestor)
    remap = []
    for n in joints:
        m = n
        while name[m] not in KEEP: m = parent[m]
        remap.append(KEEP.index(name[m]))
    # the mesh: all its primitives into one, the material as a flag
    mesh = j["meshes"][0]; P, N, J, Wt, M, I = [], [], [], [], [], []; base = 0
    mats = [mt.get("name", "") for mt in j.get("materials", [])]
    for pr in mesh["primitives"]:
        at = pr["attributes"]
        pos = acc(j, binb, at["POSITION"]).astype(float); nrm = acc(j, binb, at["NORMAL"]).astype(float)
        jo = acc(j, binb, at["JOINTS_0"]).astype(int); we = acc(j, binb, at["WEIGHTS_0"]).astype(float)
        ix = acc(j, binb, pr["indices"]).reshape(-1).astype(int)
        mj = 1 if "Joint" in mats[pr.get("material", 0)] else 0
        pos, nrm = curl(pos, nrm, jo, we, joints, name, ibm)   # (3.9.4 the hands closed round a grip)
        for v in range(len(pos)):
            acc4 = {}
            for k in range(4):
                if we[v, k] > 0: b = remap[jo[v, k]]; acc4[b] = acc4.get(b, 0) + we[v, k]
            top = sorted(acc4.items(), key=lambda t: -t[1])[:4]; s = sum(w for _, w in top) or 1
            jj = [b for b, _ in top] + [0] * (4 - len(top)); ww = [w / s for _, w in top] + [0] * (4 - len(top))
            wq = [int(round(w * 255)) for w in ww]; wq[0] += 255 - sum(wq)
            P.append(pos[v]); N.append(nrm[v]); J.append(jj); Wt.append(wq); M.append(mj)
        I.extend(ix + base); base += len(pos)
    kibm = []
    for b in KEEP: kibm.append(ibm[jidx[b]])
    # the clips: each kept bone's local rotation, the root's and pelvis's local place, sampled at FPS
    anims = {a["name"]: a for a in j["animations"]}
    out_clips = []
    for cname in CLIPS:
        a = anims[cname]; ch = {}
        for c in a["channels"]:
            s = a["samplers"][c["sampler"]]; ch[(c["target"]["node"], c["target"]["path"])] = (acc(j, binb, s["input"]).reshape(-1), acc(j, binb, s["output"]))
        t1 = max(v[0][-1] for v in ch.values()); nf = max(2, int(round(t1 * FPS)) + 1)
        def sample(node, path, t, dflt):
            if (node, path) not in ch: return dflt
            ts, vs = ch[(node, path)]
            if t <= ts[0]: return vs[0].astype(float)
            if t >= ts[-1]: return vs[-1].astype(float)
            k = np.searchsorted(ts, t) - 1; u = (t - ts[k]) / (ts[k + 1] - ts[k])
            a0, a1 = vs[k].astype(float), vs[k + 1].astype(float)
            if path == "rotation":
                if np.dot(a0, a1) < 0: a1 = -a1
                q = a0 * (1 - u) + a1 * u; return q / np.linalg.norm(q)
            return a0 * (1 - u) + a1 * u
        rot = np.zeros((nf, len(KEEP), 4)); rootT = np.zeros((nf, 3)); pelT = np.zeros((nf, 3))
        for f in range(nf):
            t = min(f / FPS, t1)
            for k, n in enumerate(keepN):
                tt = sample(n, "translation", t, rest[n][0]); rr = sample(n, "rotation", t, rest[n][1])
                if k == 0:
                    m = anc @ trs(tt, rr); rr = mat_quat(m); tt = m[:3, 3]; rootT[f] = tt
                if k == 1: pelT[f] = tt
                if rr[3] < 0: rr = -rr
                rot[f, k] = rr
        out_clips.append((cname, nf, rot, rootT, pelT, "Loop" in cname))
    rt = []
    for k, n in enumerate(keepN):
        t, r, _ = rest[n]
        if k == 0: m = anc @ trs(t, r); t = m[:3, 3]
        rt.append(t)
    # write the header
    w = sys.stdout.write
    w("// anim_ual.h - generated by tools/bake_anims.py from Quaternius' Universal Animation Library (Standard), CC0 1.0.\n")
    w("// Do not edit: run the tool again. The skeleton (23 bones), the mannequin's mesh and the clips the game uses.\n#pragma once\nnamespace ual {\n")
    w("static const int NJ = %d, NV = %d, NI = %d, NCLIP = %d; static const float FPS = %.1ff;\n" % (len(KEEP), len(P), len(I), len(out_clips), FPS))
    w("static const char* const JNAME[NJ] = { %s };\n" % ", ".join('"%s"' % b for b in KEEP))
    w("static const int PARENT[NJ] = { %s };\n" % ", ".join(str(p) for p in kparent))
    w("static const float REST_T[NJ][3] = { %s };\n" % ", ".join("{%.5ff,%.5ff,%.5ff}" % tuple(t) for t in rt))
    w("static const float INV_BIND[NJ][16] = {\n")
    for m in kibm: w("  {%s},\n" % ",".join("%.6ff" % v for v in m.T.reshape(-1)))   # (column-major, as the game's M4)
    w("};\n")
    w("static const float VPOS[NV][3] = {\n"); [w("{%.4ff,%.4ff,%.4ff}," % tuple(p) + ("\n" if i % 6 == 5 else "")) for i, p in enumerate(P)]; w("};\n")
    w("static const signed char VNRM[NV][3] = {\n"); [w("{%d,%d,%d}," % tuple(int(round(c * 127)) for c in n) + ("\n" if i % 12 == 11 else "")) for i, n in enumerate(N)]; w("};\n")
    w("static const unsigned char VJNT[NV][4] = {\n"); [w("{%d,%d,%d,%d}," % tuple(jj) + ("\n" if i % 12 == 11 else "")) for i, jj in enumerate(J)]; w("};\n")
    w("static const unsigned char VWGT[NV][4] = {\n"); [w("{%d,%d,%d,%d}," % tuple(ww) + ("\n" if i % 12 == 11 else "")) for i, ww in enumerate(Wt)]; w("};\n")
    w("static const unsigned char VMAT[NV] = {\n"); [w("%d," % m + ("\n" if i % 40 == 39 else "")) for i, m in enumerate(M)]; w("};\n")
    w("static const unsigned short IDX[NI] = {\n"); [w("%d," % v + ("\n" if i % 24 == 23 else "")) for i, v in enumerate(I)]; w("};\n")
    w("struct Clip { const char* name; int frames; bool loop; const short* rot; const float* rootT; const float* pelT; };\n")
    for ci, (cname, nf, rot, rootT, pelT, loop) in enumerate(out_clips):
        q = np.clip(np.round(rot * 32767), -32767, 32767).astype(int).reshape(-1)
        w("static const short ROT_%d[%d] = {\n" % (ci, len(q))); [w("%d," % v + ("\n" if i % 32 == 31 else "")) for i, v in enumerate(q)]; w("};\n")
        w("static const float ROOT_%d[%d] = {%s};\n" % (ci, nf * 3, ",".join("%.4ff" % v for v in rootT.reshape(-1))))
        w("static const float PEL_%d[%d] = {%s};\n" % (ci, nf * 3, ",".join("%.4ff" % v for v in pelT.reshape(-1))))
    w("static const Clip CLIPS[NCLIP] = {\n")
    for ci, (cname, nf, _, _, _, loop) in enumerate(out_clips): w('  { "%s", %d, %s, ROT_%d, ROOT_%d, PEL_%d },\n' % (cname, nf, "true" if loop else "false", ci, ci, ci))
    w("};\n}  // namespace ual\n")

if __name__ == "__main__":
    main()
