#!/usr/bin/env python3
"""fcf_anim.py - animation clips for the people on foot (roadmap 3.7, groundwork; the engine does not read them yet).

Reads the clips of Quaternius' Universal Animation Library (CC0; its glTF: a .gltf with its .bin beside it), moves them
onto the game's skeleton (22 bones, docs/ANIMATION.md), resamples them to 30 Hz, packs each bone's turn of each frame
into 48 bits and the hips' position into three 16-bit numbers, and writes src/anim_clips.h. Then it checks what it
wrote, from the packed numbers back: the joints against the source's, the feet against the ground, the loops' seams.

    python3 -I tools/anim/fcf_anim.py <AnimationLibrary_Godot_Standard.gltf> --list
    python3 -I tools/anim/fcf_anim.py <the .gltf> -o src/anim_clips.h            (the default clips)
    python3 -I tools/anim/fcf_anim.py <the .gltf> -o /tmp/x.h --clips Walk_Loop,Roll_RM --dump /tmp/py.txt

The library is not in this repository: tools/anim/get_ual.sh fetches it. It is somebody else's file: run this with -I,
from a directory that isn't the download's. Only the standard library is needed; with numpy the body's own mesh is
bent by the packed clips too and its lowest point checked (--no-mesh skips that).

The game's axes are glTF's: y up, z forward, and someone facing +z has their LEFT hand at +x (foot.h). Metres.
"""
import argparse, json, math, os, struct, sys

HZ = 30
POS_Q = 2048          # the hips' position: 1/2048 m a step (0.5 mm; 16 m either way)
HEIGHT = 1.8          # the body's height in the game, metres
# the game's skeleton: (name, parent, the library's bone). A parent comes before its children. The library's 30 finger
# bones are left out (what they carry goes with the hand); its 'root' is the person's own place and heading in the game.
BONES = [
    ("hips", -1, "DEF-hips"), ("spine1", 0, "DEF-spine.001"), ("spine2", 1, "DEF-spine.002"), ("chest", 2, "DEF-spine.003"),
    ("neck", 3, "DEF-neck"), ("head", 4, "DEF-head"),
    ("clavicle_l", 3, "DEF-shoulder.L"), ("upperarm_l", 6, "DEF-upper_arm.L"), ("forearm_l", 7, "DEF-forearm.L"), ("hand_l", 8, "DEF-hand.L"),
    ("clavicle_r", 3, "DEF-shoulder.R"), ("upperarm_r", 10, "DEF-upper_arm.R"), ("forearm_r", 11, "DEF-forearm.R"), ("hand_r", 12, "DEF-hand.R"),
    ("thigh_l", 0, "DEF-thigh.L"), ("shin_l", 14, "DEF-shin.L"), ("foot_l", 15, "DEF-foot.L"), ("toe_l", 16, "DEF-toe.L"),
    ("thigh_r", 0, "DEF-thigh.R"), ("shin_r", 18, "DEF-shin.R"), ("foot_r", 19, "DEF-foot.R"), ("toe_r", 20, "DEF-toe.R"),
]
NB = len(BONES)
TOES = (17, 21)
DEFAULT_CLIPS = ["Idle_Loop", "Walk_Loop", "Jog_Fwd_Loop", "Sprint_Loop", "Crouch_Idle_Loop", "Crouch_Fwd_Loop", "Jump_Start", "Jump_Loop",
                 "Jump_Land", "Roll", "Pistol_Idle_Loop", "Pistol_Aim_Neutral", "Pistol_Aim_Up", "Pistol_Aim_Down", "Pistol_Shoot", "Pistol_Reload",
                 "Hit_Chest", "Hit_Head", "Death01"]

# ---- quaternions (x, y, z, w) and vectors, plain Python ----
def qmul(a, b):
    ax, ay, az, aw = a; bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx, aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz)
def qconj(q): return (-q[0], -q[1], -q[2], q[3])
def qnorm(q):
    n = math.sqrt(sum(c * c for c in q)); return tuple(c / n for c in q)
def qrot(q, v):
    x, y, z, w = q; vx, vy, vz = v
    tx, ty, tz = 2 * (y * vz - z * vy), 2 * (z * vx - x * vz), 2 * (x * vy - y * vx)
    return (vx + w * tx + y * tz - z * ty, vy + w * ty + z * tx - x * tz, vz + w * tz + x * ty - y * tx)
def qslerp(a, b, t):
    d = sum(x * y for x, y in zip(a, b))
    if d < 0: b = tuple(-c for c in b); d = -d
    if d > 0.9995: return qnorm(tuple(x + (y - x) * t for x, y in zip(a, b)))
    th = math.acos(d); s = math.sin(th); ka = math.sin((1 - t) * th) / s; kb = math.sin(t * th) / s
    return tuple(ka * x + kb * y for x, y in zip(a, b))
def qangle(a, b): return 2 * math.degrees(math.acos(min(1.0, abs(sum(x * y for x, y in zip(a, b))))))
def vadd(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def vsub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def vmul(a, k): return (a[0] * k, a[1] * k, a[2] * k)
def vlen(a): return math.sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2])

# ---- the 48-bit turn: the largest of the four left out (its place in the top bits of the first two words), the other
# three 15 bits each, -1/sqrt2..1/sqrt2. The same turn always packs the same way (largest made positive). ----
R2 = math.sqrt(0.5)
def qpack(q):
    i = max(range(4), key=lambda k: abs(q[k]))
    if q[i] < 0: q = tuple(-c for c in q)
    w = [min(32767, max(0, int(round((q[k] / R2 * 0.5 + 0.5) * 32767)))) for k in range(4) if k != i]
    return (w[0] | ((i & 1) << 15), w[1] | ((i >> 1) << 15), w[2])
def qunpack(w):
    i = (w[0] >> 15) | ((w[1] >> 15) << 1)
    c = [((x & 32767) / 32767.0 * 2 - 1) * R2 for x in w]
    c.insert(i, math.sqrt(max(0.0, 1 - sum(x * x for x in c))))
    return tuple(c)

# ---- glTF ----
class Gltf:
    FMT = {5120: "b", 5121: "B", 5122: "h", 5123: "H", 5125: "I", 5126: "f"}
    NC = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}
    def __init__(self, path):
        self.g = json.load(open(path)); d = os.path.dirname(os.path.abspath(path)); self.bufs = []
        for b in self.g["buffers"]:
            uri = b.get("uri", "")
            if not uri or uri.startswith("data:") or "/" in uri or "\\" in uri or ".." in uri: raise SystemExit("this tool reads a .gltf with its .bin beside it")
            self.bufs.append(open(os.path.join(d, uri), "rb").read())
        self.nodes = self.g["nodes"]; self.parent = {}
        for i, n in enumerate(self.nodes):
            for c in n.get("children", []): self.parent[c] = i
        self.order = []      # every node, a parent before its children
        def walk(i):
            self.order.append(i)
            for c in self.nodes[i].get("children", []): walk(c)
        for i in range(len(self.nodes)):
            if i not in self.parent: walk(i)
        self.byname = {n.get("name"): i for i, n in enumerate(self.nodes)}
    def acc(self, k):
        a = self.g["accessors"][k]; v = self.g["bufferViews"][a["bufferView"]]; nc = self.NC[a["type"]]; f = self.FMT[a["componentType"]]
        size = struct.calcsize("<" + f) * nc; stride = v.get("byteStride") or size; off = v.get("byteOffset", 0) + a.get("byteOffset", 0); buf = self.bufs[v["buffer"]]
        if "sparse" in a: raise SystemExit("sparse accessors are not read")
        out = [struct.unpack_from("<%d%s" % (nc, f), buf, off + i * stride) for i in range(a["count"])]
        if a.get("normalized"):
            k = {"b": 127.0, "B": 255.0, "h": 32767.0, "H": 65535.0}[f]; out = [tuple(max(c / k, -1.0) for c in r) for r in out]
        return out
    def rest(self):
        return [(tuple(n.get("translation", (0, 0, 0))), tuple(n.get("rotation", (0, 0, 0, 1))), tuple(n.get("scale", (1, 1, 1)))) for n in self.nodes]
    # every node's place in the model: (turn, position, size). Sizes are taken as the same every way (checked: worst)
    def world(self, local):
        W = [None] * len(self.nodes); worst = 0.0
        for i in self.order:
            t, r, s = local[i]; worst = max(worst, max(s) - min(s)); k = (s[0] + s[1] + s[2]) / 3.0
            if i in self.parent:
                pq, pp, ps = W[self.parent[i]]; W[i] = (qnorm(qmul(pq, r)), vadd(pp, vmul(qrot(pq, t), ps)), ps * k)
            else: W[i] = (qnorm(r), t, k)
        return W, worst

class Track:
    def __init__(self, times, vals, step): self.t = times; self.v = vals; self.step = step
    def at(self, t, rot):
        T = self.t
        if t <= T[0]: return self.v[0]
        if t >= T[-1]: return self.v[-1]
        lo, hi = 0, len(T) - 1
        while hi - lo > 1:
            m = (lo + hi) // 2
            if T[m] <= t: lo = m
            else: hi = m
        if self.step: return self.v[lo]
        u = (t - T[lo]) / (T[hi] - T[lo]); a, b = self.v[lo], self.v[hi]
        return qslerp(a, b, u) if rot else tuple(x + (y - x) * u for x, y in zip(a, b))

def load_clip(G, anim):
    tr = {}; t0, t1 = 1e9, -1e9
    for c in anim["channels"]:
        s = anim["samplers"][c["sampler"]]; node = c["target"].get("node"); path = c["target"]["path"]
        if node is None or path == "weights": continue
        if s.get("interpolation", "LINEAR") == "CUBICSPLINE": raise SystemExit("cubic-spline tracks are not read (%s)" % anim.get("name"))
        times = [x[0] for x in G.acc(s["input"])]; vals = G.acc(s["output"])
        if path == "rotation": vals = [qnorm(v) for v in vals]
        tr[(node, path)] = Track(times, vals, s.get("interpolation") == "STEP"); t0 = min(t0, times[0]); t1 = max(t1, times[-1])
    return tr, t0, t1
def pose_at(G, rest, tr, t):
    loc = list(rest)
    for (node, path), k in tr.items():
        T, R, S = loc[node]
        if path == "translation": T = k.at(t, False)
        elif path == "rotation": R = k.at(t, True)
        elif path == "scale": S = k.at(t, False)
        loc[node] = (T, R, S)
    return G.world(loc)

# the game skeleton's joints from its bones' turns (from rest, in the model) and the hips' position
def fk(turns_local, hips, off):
    Gq = [None] * NB; P = [None] * NB
    for b, (_, par, _) in enumerate(BONES):
        if par < 0: Gq[b] = turns_local[b]; P[b] = hips
        else: Gq[b] = qnorm(qmul(Gq[par], turns_local[b])); P[b] = vadd(P[par], qrot(Gq[par], off[b]))
    return Gq, P

def convert(G, anim, src, rest, rest_world, scale, off):
    name = anim["name"]; tr, t0, t1 = load_clip(G, anim); dur = t1 - t0; loop = name.endswith("_Loop")
    n = max(1, int(round(dur * HZ))); frames = n if loop else n + 1
    times = [t0 + dur * i / n for i in range(frames)]
    ref = []; ws = 0.0
    for t in times + ([t1] if loop else []):
        W, worst = pose_at(G, rest, tr, t); ws = max(ws, worst)
        D = [qnorm(qmul(W[src[b]][0], qconj(rest_world[src[b]][0]))) for b in range(NB)]      # each bone's turn from rest, in the model
        L = [D[b] if BONES[b][1] < 0 else qnorm(qmul(qconj(D[BONES[b][1]]), D[b])) for b in range(NB)]
        ref.append({"L": L, "hips": vmul(W[src[0]][1], scale), "src": [vmul(W[src[b]][1], scale) for b in range(NB)]})
    end = ref.pop() if loop else None
    for f in ref: f["fk0"] = fk(f["L"], f["hips"], off)[1]      # (the game skeleton's joints before anything is changed or packed)
    # a loop whose last key isn't quite its first (the jog: 23 mm out) is closed: the difference is taken out little by
    # little along the clip, so the frame after the last is exactly the first
    closed = 0.0
    if loop:
        dq = [qmul(ref[0]["L"][b], qconj(end["L"][b])) for b in range(NB)]; dh = vsub(ref[0]["hips"], end["hips"])
        closed = max(vlen(vsub(a, b)) for a, b in zip(end["src"], ref[0]["src"]))
        if closed > 1e-5:
            for i, f in enumerate(ref):
                u = i / float(n); f["L"] = [qnorm(qmul(qslerp((0, 0, 0, 1), dq[b], u), f["L"][b])) for b in range(NB)]; f["hips"] = vadd(f["hips"], vmul(dh, u))
    for f in ref: f["want"] = fk(f["L"], f["hips"], off)[1]
    # a held pose (the aim poses: two equal keys) is one frame
    still = all(qangle(f["L"][b], ref[0]["L"][b]) < 0.01 for f in ref for b in range(NB)) and all(vlen(vsub(f["hips"], ref[0]["hips"])) < 1e-4 for f in ref)
    if still and not loop: ref = ref[:1]; frames = 1
    rot = []; pos = []
    for f in ref:
        for b in range(NB): rot.extend(qpack(f["L"][b]))
        for c in f["hips"]:
            q = int(round(c * POS_Q))
            if not -32768 <= q <= 32767: raise SystemExit("%s: the hips go further than the 16-bit position reaches" % name)
            pos.append(q)
    return {"name": name, "loop": loop, "frames": frames, "seconds": dur if frames > 1 else 0.0, "rot": rot, "pos": pos, "ref": ref, "end": end, "scale_spread": ws, "closed_mm": 1000 * closed}

def decode(c, f):   # frame f from the packed numbers: local turns, hips
    L = [qunpack(c["rot"][(f * NB + b) * 3:(f * NB + b) * 3 + 3]) for b in range(NB)]
    return L, tuple(x / POS_Q for x in c["pos"][f * 3:f * 3 + 3])

def check(c, off, rest_len):
    """From the packed numbers: joints against the source's, bone lengths, toes' height, the loop's seam, stride speed.
    retarget_mm: the game skeleton's joints (not packed) against the library's own joints, scaled. pack_mm: what packing
    moved. moved_mm: what closing a loop moved (0 for the rest)."""
    r = {"pack_mm": 0.0, "retarget_mm": 0.0, "moved_mm": 0.0, "len_err_mm": 0.0, "src_len_err_mm": 0.0, "turn_err_deg": 0.0}; P_all = []
    for f in range(c["frames"]):
        L, hips = decode(c, f); Gq, P = fk(L, hips, off); P_all.append(P); ref = c["ref"][f]
        for b in range(NB):
            r["pack_mm"] = max(r["pack_mm"], 1000 * vlen(vsub(P[b], ref["want"][b])))
            r["retarget_mm"] = max(r["retarget_mm"], 1000 * vlen(vsub(ref["fk0"][b], ref["src"][b])))
            r["moved_mm"] = max(r["moved_mm"], 1000 * vlen(vsub(ref["want"][b], ref["fk0"][b])))
            r["turn_err_deg"] = max(r["turn_err_deg"], qangle(L[b], ref["L"][b]))
            par = BONES[b][1]
            if par >= 0:
                r["len_err_mm"] = max(r["len_err_mm"], 1000 * abs(vlen(vsub(P[b], P[par])) - rest_len[b]))
                r["src_len_err_mm"] = max(r["src_len_err_mm"], 1000 * abs(vlen(vsub(ref["src"][b], ref["src"][par])) - rest_len[b]))
    toe = [min(P[t][1] for t in TOES) for P in P_all]; r["toe_low_min"] = min(toe); r["toe_low_max"] = max(toe)
    n = c["frames"]
    if c["loop"] and n > 2:
        step = lambda a, b: max(vlen(vsub(P_all[a][k], P_all[b][k])) for k in range(NB))
        inside = [step(i, i + 1) for i in range(n - 1)]; r["seam_mm"] = 1000 * step(n - 1, 0); r["step_mean_mm"] = 1000 * sum(inside) / len(inside); r["step_max_mm"] = 1000 * max(inside)
        # the seam's jolt: how much the step over the seam differs from the steps either side of it, against the same
        # between neighbouring steps inside the clip (the worst there). At or under 1: the seam is as smooth as the clip
        jolt = lambda i: max(vlen(vsub(vsub(P_all[(i + 1) % n][k], P_all[i % n][k]), vsub(P_all[i % n][k], P_all[(i - 1) % n][k]))) for k in range(NB))
        worst = max(jolt(i) for i in range(1, n - 1)); r["seam_jolt"] = max(jolt(n - 1), jolt(0)) / worst if worst > 1e-9 else 0.0
        # how fast the ground would have to pass under the planted toes (the clip is walked on the spot)
        dt = c["seconds"] / n; lowest = min(toe); v = []
        for t in TOES:
            for i in range(n):
                if P_all[i][t][1] < lowest + 0.02 and P_all[(i + 1) % n][t][1] < lowest + 0.02: v.append((P_all[i][t][2] - P_all[(i + 1) % n][t][2]) / dt)
        v.sort(); r["speed"] = v[len(v) // 2] if v else 0.0      # (the middle one: the frames a foot lands or leaves on are off)
        if abs(r["speed"]) < 0.05: r["speed"] = 0.0
    return r, P_all

def mesh_check(G, clips, src, rest_world, scale, off):
    """With numpy: the library's own body, bent by the game's bones from the packed clips (fingers riding the hands),
    against the same body bent by the library's bones; and its lowest point each frame."""
    import numpy as np
    skin = G.g["skins"][0]; joints = skin["joints"]; ibm = np.array(G.acc(skin["inverseBindMatrices"]), dtype=np.float64).reshape(-1, 4, 4).transpose(0, 2, 1)
    mesh_node = next(i for i, n in enumerate(G.nodes) if "mesh" in n and n.get("skin") == 0)
    V = []; J = []; Wt = []
    for p in G.g["meshes"][G.nodes[mesh_node]["mesh"]]["primitives"]:
        a = p["attributes"]; V += G.acc(a["POSITION"]); J += G.acc(a["JOINTS_0"]); Wt += G.acc(a["WEIGHTS_0"])
    V = np.array(V); J = np.array(J); Wt = np.array(Wt, dtype=np.float64); Wt /= Wt.sum(1, keepdims=True); V1 = np.concatenate([V, np.ones((len(V), 1))], 1)
    def qm(q):
        x, y, z, w = q
        return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
    def bend(M):   # M: a 4x4 for each of the skin's joints
        out = np.zeros((len(V), 3))
        for k in range(4): out += Wt[:, k:k + 1] * np.einsum("nij,nj->ni", M[J[:, k]], V1)[:, :3]
        return out
    # how far the skin's bind matrices are from the nodes' rest (the tool binds at the nodes' rest)
    bind_gap = 0.0
    for k, j in enumerate(joints):
        q, p, s = rest_world[j]; m = np.eye(4); m[:3, :3] = qm(q) * s; m[:3, 3] = p; bind_gap = max(bind_gap, float(np.abs(m @ ibm[k] - np.eye(4)).max()))
    # each of the skin's joints: the game bone that carries it (itself, or the nearest kept bone above it)
    game_of = {src[b]: b for b in range(NB)}; carrier = []
    for j in joints:
        k = j
        while k not in game_of and k in G.parent: k = G.parent[k]
        carrier.append(game_of.get(k, 0))
    fingers = np.array([j not in game_of for j in joints]); loose = (Wt * fingers[J]).sum(1) > 1e-6      # vertices that hang on a left-out bone at all
    res = {"bind_gap": bind_gap, "verts": len(V), "finger_verts": int(loose.sum())}
    rest = G.rest()
    for c in clips:
        tr, t0, t1 = load_clip(G, next(a for a in G.g["animations"] if a["name"] == c["name"])); low = []; gap = 0.0; gap_f = 0.0; n = c["frames"]
        for f in range(n):
            L, hips = decode(c, f); Gq, P = fk(L, hips, off); M = np.zeros((len(joints), 4, 4))
            for k in range(len(joints)):
                b = carrier[k]; R = qm(Gq[b]); m = np.eye(4); m[:3, :3] = R * scale; m[:3, 3] = np.array(P[b]) - R @ (np.array(rest_world[src[b]][1]) * scale); M[k] = m
            A = bend(M); low.append(float(A[:, 1].min()))
            t = t0 if n == 1 else t0 + (t1 - t0) * f / (n if c["loop"] else n - 1); W, _ = pose_at(G, rest, tr, t)
            for k, j in enumerate(joints):
                q, p, s = W[j]; m = np.eye(4); m[:3, :3] = qm(q) * s; m[:3, 3] = p; M[k] = scale * (m @ ibm[k]); M[k][3, 3] = 1
            B = bend(M); d = np.linalg.norm(A - B, axis=1); gap = max(gap, float(d[~loose].max())); gap_f = max(gap_f, float(d[loose].max()) if loose.any() else 0.0)
        res[c["name"]] = {"low_min": min(low), "low_max": max(low), "gap_mm": 1000 * gap, "finger_gap_mm": 1000 * gap_f}
    return res

def write_header(path, clips, off, src_note):
    o = []; w = o.append
    w("// anim_clips.h - WRITTEN BY tools/anim/fcf_anim.py: do not edit. Animation clips for the people on foot (roadmap 3.7,")
    w("// groundwork: nothing includes this yet). docs/ANIMATION.md has the skeleton, the format and the plan.")
    w("// The clips are from Quaternius' Universal Animation Library (standard version), CC0 1.0: public domain. Not")
    w("// motion capture: animated by hand. " + src_note)
    w("//")
    w("// A clip: 'frames' poses, 'seconds' long (30 a second, near enough: a loop's frames are spread over its exact length,")
    w("// so play it by phase, frame = t/seconds*frames, wrapping; any other clip's last frame is at 'seconds'). A pose: for")
    w("// each of the NB bones its turn from the rest pose, in its parent's frame (the hips': in the model), three 16-bit")
    w("// words (quat), then the hips' position in the model, three 16-bit numbers of 1/POS_Q m. Axes: y up, z forward, the")
    w("// body's left hand at +x. At rest (every turn none) the body stands in a T at the origin; REST: each joint from its")
    w("// parent's, metres (the hips': from the ground under them).")
    w("#pragma once")
    w("#include <math.h>")
    w("namespace aclip {")
    w("static const int NB = %d, HZ = %d, POS_Q = %d;" % (NB, HZ, POS_Q))
    w("enum { " + ", ".join("B_%s" % b[0].upper() for b in BONES) + " };")
    w("static const char* const BONE[NB] = { " + ", ".join('"%s"' % b[0] for b in BONES) + " };")
    w("static const signed char PARENT[NB] = { " + ", ".join(str(b[1]) for b in BONES) + " };")
    w("static const float REST[NB][3] = {")
    for b in range(NB): w("    { %.5ff, %.5ff, %.5ff },   // %s" % (off[b][0], off[b][1], off[b][2], BONES[b][0]))
    w("};")
    w("struct Clip { const char* name; int frames; float seconds; bool loop; float speed; const unsigned short* rot; const short* pos; };")
    w("//   speed: for a loop walked on the spot, how fast the ground passes under its planted feet (m/s): move the person that fast")
    def arr(kind, name, vals):
        w("static const %s %s[%d] = {" % (kind, name, len(vals)))
        for i in range(0, len(vals), 30): w(",".join(str(v) for v in vals[i:i + 30]) + ",")
        w("};")
    for c in clips:
        arr("unsigned short", "ROT_" + c["name"], c["rot"]); arr("short", "POS_" + c["name"], c["pos"])
    w("enum { " + ", ".join("C_" + c["name"].upper() for c in clips) + ", NCLIPS };")
    w("static const Clip CLIPS[NCLIPS] = {")
    for c in clips: w('    { "%s", %d, %.6ff, %s, %.3ff, ROT_%s, POS_%s },' % (c["name"], c["frames"], c["seconds"], "true" if c["loop"] else "false", c.get("speed", 0.0), c["name"], c["name"]))
    w("};")
    w("// one packed turn (x, y, z, w). The largest of the four was left out: its place is in the top bits of the first two")
    w("// words, the other three are 15 bits each. It comes out with that largest one positive: when blending two turns, flip")
    w("// one if their dot is negative (mix does)")
    w("static inline void quat(const unsigned short* w, float q[4]) {")
    w("    int i = (w[0] >> 15) | ((w[1] >> 15) << 1), k = 0; float s = 0;")
    w("    for (int j = 0; j < 4; j++) if (j != i) { float c = ((w[k++] & 32767) / 32767.0f * 2 - 1) * 0.70710678f; q[j] = c; s += c * c; }")
    w("    q[i] = sqrtf(s < 1 ? 1 - s : 0);")
    w("}")
    w("static inline void mix(const float a[4], const float b[4], float u, float q[4]) {   // (the short way round, made a turn again)")
    w("    float d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3], kb = d < 0 ? -u : u, n = 0;")
    w("    for (int j = 0; j < 4; j++) { q[j] = a[j] * (1 - u) + b[j] * kb; n += q[j] * q[j]; }")
    w("    n = n > 0 ? 1 / sqrtf(n) : 0; for (int j = 0; j < 4; j++) q[j] *= n;")
    w("}")
    w("// the pose at t seconds into a clip: every bone's local turn, and the hips' position")
    w("static inline void sample(const Clip& c, float t, float q[][4], float hips[3]) {")
    w("    float f = c.frames > 1 && c.seconds > 0 ? t / c.seconds * (c.loop ? c.frames : c.frames - 1) : 0; int a, b;")
    w("    if (c.loop) { f -= floorf(f / c.frames) * c.frames; a = (int)f; if (a >= c.frames) a = 0; b = (a + 1) % c.frames; }")
    w("    else { if (f < 0) f = 0; if (f > c.frames - 1) f = (float)(c.frames - 1); a = (int)f; b = a + 1 < c.frames ? a + 1 : a; }")
    w("    float u = f - a;")
    w("    for (int k = 0; k < NB; k++) { float qa[4], qb[4]; quat(c.rot + (a * NB + k) * 3, qa); quat(c.rot + (b * NB + k) * 3, qb); mix(qa, qb, u, q[k]); }")
    w("    for (int j = 0; j < 3; j++) hips[j] = (c.pos[a * 3 + j] * (1 - u) + c.pos[b * 3 + j] * u) / POS_Q;")
    w("}")
    w("static inline void turn(const float q[4], const float v[3], float o[3]) {   // v turned by q")
    w("    float tx = 2 * (q[1] * v[2] - q[2] * v[1]), ty = 2 * (q[2] * v[0] - q[0] * v[2]), tz = 2 * (q[0] * v[1] - q[1] * v[0]);")
    w("    o[0] = v[0] + q[3] * tx + q[1] * tz - q[2] * ty; o[1] = v[1] + q[3] * ty + q[2] * tx - q[0] * tz; o[2] = v[2] + q[3] * tz + q[0] * ty - q[1] * tx;")
    w("}")
    w("// the pose in the model: each bone's turn from rest (g) and its joint's position (p), from the local turns")
    w("static inline void model(const float q[][4], const float hips[3], float g[][4], float p[][3]) {")
    w("    for (int k = 0; k < NB; k++) { int a = PARENT[k];")
    w("        if (a < 0) { for (int j = 0; j < 4; j++) g[k][j] = q[k][j]; for (int j = 0; j < 3; j++) p[k][j] = hips[j]; continue; }")
    w("        const float* x = g[a]; const float* y = q[k]; float o[3];")
    w("        g[k][0] = x[3] * y[0] + x[0] * y[3] + x[1] * y[2] - x[2] * y[1]; g[k][1] = x[3] * y[1] - x[0] * y[2] + x[1] * y[3] + x[2] * y[0];")
    w("        g[k][2] = x[3] * y[2] + x[0] * y[1] - x[1] * y[0] + x[2] * y[3]; g[k][3] = x[3] * y[3] - x[0] * y[0] - x[1] * y[1] - x[2] * y[2];")
    w("        turn(x, REST[k], o); for (int j = 0; j < 3; j++) p[k][j] = p[a][j] + o[j]; }")
    w("}")
    w("}  // namespace aclip")
    open(path, "w").write("\n".join(o) + "\n")

def main():
    ap = argparse.ArgumentParser(description="Universal Animation Library glTF -> src/anim_clips.h")
    ap.add_argument("gltf"); ap.add_argument("-o", "--out"); ap.add_argument("--clips", help="names, comma separated, or 'all' (default: %s)" % ",".join(DEFAULT_CLIPS))
    ap.add_argument("--list", action="store_true"); ap.add_argument("--no-mesh", action="store_true"); ap.add_argument("--dump", help="write every joint of every frame (from the packed numbers) as text")
    ap.add_argument("--check-cpp", action="store_true", help="compile tools/anim/check_clips.cpp against the header written and compare")
    ap.add_argument("--source-note", default="", help="a line for the header: where the file came from")
    a = ap.parse_args()
    G = Gltf(a.gltf); anims = {x["name"]: x for x in G.g["animations"]}
    if a.list:
        for n, x in anims.items():
            tr, t0, t1 = load_clip(G, x); print("%-26s %6.3f s  %3d keys" % (n, t1 - t0, max(len(k.t) for k in tr.values())))
        return
    missing = [b[2] for b in BONES if b[2] not in G.byname]
    if missing: raise SystemExit("not the Universal Animation Library's skeleton: no bone " + ", ".join(missing))
    src = [G.byname[b[2]] for b in BONES]
    for b, (_, par, _) in enumerate(BONES):   # the game's parent must be the library's (nothing left out between them)
        if par >= 0 and G.parent.get(src[b]) != src[par]: raise SystemExit("bone %s's parent differs in the file" % BONES[b][0])
    rest = G.rest(); rest_world, spread = G.world(rest)
    # the body's height: its mesh's top at rest (its soles are at 0)
    tops = [G.g["accessors"][p["attributes"]["POSITION"]]["max"][1] for m in G.g["meshes"] for p in m["primitives"]]; height = max(tops) * rest_world[src[0]][2]
    scale = HEIGHT / height
    P0 = [vmul(rest_world[src[b]][1], scale) for b in range(NB)]
    off = [P0[b] if BONES[b][1] < 0 else vsub(P0[b], P0[BONES[b][1]]) for b in range(NB)]; rest_len = [vlen(o) for o in off]
    print("source: %d clips, %d nodes; body %.4f m tall at rest, scaled by %.4f to %.2f m; sizes uneven by at most %.1e" % (len(anims), len(G.nodes), height, scale, HEIGHT, spread))
    names = list(anims) if a.clips == "all" else (a.clips.split(",") if a.clips else DEFAULT_CLIPS)
    names = [n for n in names if n != "A_TPose"] if a.clips == "all" else names
    clips = []
    for n in names:
        if n not in anims: raise SystemExit("no clip %s (see --list)" % n)
        clips.append(convert(G, anims[n], src, rest, rest_world, scale, off))
    print("\n%-20s %4s %6s %4s %6s | %8s %7s %8s %7s %8s | %7s %7s | %8s %8s %8s %5s | %5s" % ("clip", "frm", "sec", "loop", "bytes", "retgt mm", "pack mm", "pack deg", "len mm", "srcln mm", "toe lo", "toe hi", "closed mm", "seam mm", "step avg", "jolt", "m/s"))
    total = 0; dump = []
    for c in clips:
        r, P_all = check(c, off, rest_len); c["check"] = r; c["speed"] = round(r.get("speed", 0.0), 3) if c["loop"] else 0.0
        c["bytes"] = 2 * (len(c["rot"]) + len(c["pos"])); total += c["bytes"]
        lp = "seam_mm" in r
        print("%-20s %4d %6.3f %4s %6d | %8.4f %7.3f %8.4f %7.4f %8.4f | %7.4f %7.4f | %8s %8s %8s %5s | %5s" % (c["name"], c["frames"], c["seconds"], "yes" if c["loop"] else "", c["bytes"],
              r["retarget_mm"], r["pack_mm"], r["turn_err_deg"], r["len_err_mm"], r["src_len_err_mm"], r["toe_low_min"], r["toe_low_max"],
              "%.2f" % c["closed_mm"] if lp else "", "%.2f" % r["seam_mm"] if lp else "", "%.2f" % r["step_mean_mm"] if lp else "", "%.2f" % r["seam_jolt"] if lp else "", "%.2f" % r["speed"] if lp else ""))
        for f, P in enumerate(P_all):
            for b in range(NB): dump.append("%s %d %d %.5f %.5f %.5f" % (c["name"], f, b, P[b][0], P[b][1], P[b][2]))
    secs = sum(c["seconds"] for c in clips)
    print("total: %d clips, %.1f s, %d bytes packed (%.0f bytes a second; unpacked floats would be %d)" % (len(clips), secs, total, total / max(secs, 1e-9), sum(c["frames"] for c in clips) * (NB * 16 + 12)))
    print("  rest toe height %.4f m; scale tracks uneven by at most %.1e" % (min(P0[t][1] for t in TOES), max(c["scale_spread"] for c in clips)))
    if not a.no_mesh:
        try:
            m = mesh_check(G, clips, src, rest_world, scale, off)
            print("\nthe library's body (%d vertices, %d of them on finger bones) bent by the packed clips: bind matrices off the rest pose by %.1e" % (m["verts"], m["finger_verts"], m["bind_gap"]))
            print("%-20s %9s %9s %12s %14s" % ("clip", "lowest lo", "lowest hi", "vs source mm", "fingers' mm"))
            for c in clips: x = m[c["name"]]; print("%-20s %9.4f %9.4f %12.3f %14.3f" % (c["name"], x["low_min"], x["low_max"], x["gap_mm"], x["finger_gap_mm"]))
        except ImportError: print("\n(no numpy: the mesh check was NOT run)")
    if a.dump: open(a.dump, "w").write("\n".join(dump) + "\n")
    if a.out:
        write_header(a.out, clips, off, a.source_note); print("\nwrote %s (%d bytes of text)" % (a.out, os.path.getsize(a.out)))
    if a.check_cpp:   # the header read back by its own C++ (tools/anim/check_clips.cpp), against the joints worked out here
        import subprocess, tempfile
        if not a.out: raise SystemExit("--check-cpp needs -o")
        here = os.path.dirname(os.path.abspath(__file__)); exe = os.path.join(tempfile.mkdtemp(), "check_clips")
        subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", os.path.dirname(os.path.abspath(a.out)), os.path.join(here, "check_clips.cpp"), "-o", exe], check=True)
        r = subprocess.run([exe], capture_output=True, text=True); got = r.stdout.split("\n"); worst = 0.0
        if r.returncode or len(got) != len(dump) + 1: raise SystemExit("check_clips failed: " + r.stderr[-200:])
        for x, y in zip(got, dump):
            x = x.split(); y = y.split()
            if x[:3] != y[:3]: raise SystemExit("check_clips: lines differ: %s / %s" % (x, y))
            worst = max(worst, max(abs(float(u) - float(v)) for u, v in zip(x[3:], y[3:])))
        print("the header read back by its C++ (-Wall -Wextra -Werror): %d joints, at most %.3f mm from this tool's; %s" % (len(dump), 1000 * worst, r.stderr.strip()))
        if worst > 2e-4: raise SystemExit("the C++ reading disagrees")

if __name__ == "__main__": main()
