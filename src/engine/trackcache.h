#pragma once
// 3.6.9 the track cache: a built track kept on the drive, so it is read instead of built.
//
// What is kept: the World as its build left it (every member that isn't scratch: the ground's heights, the roads and
// their branches, every box and ramp a car can hit, the cells, the tunnels...) and each of its meshes as gfx::MeshPrep,
// the form the graphics backend uploads from (on the 360: already cut into its chunks). Loading fills a World and its
// queue of uploads, exactly as a build with deferGPU does: the uploads then go in a few ms a frame (World::finishGPUStep).
// A file is written beside its place and then renamed over it, carries its length and a checksum, and names the
// build that wrote it (compile date and time: a new XEX or binary builds its tracks again) and what it was built
// from (the track's definition, preview or full map, the layout): anything that doesn't match is built again.
//
// The data is in the machine's own byte order: each machine writes the files it reads.
// Compression: LZ4's block format (our own coder; the format is public), on the data with its bytes regrouped by
// position in each 4-byte word first (floats compress far better that way).
#include <type_traits>
#include <deque>
#include <functional>

namespace tcache {
static const uint32_t FORMAT = 29;   // (6.6 the forests)   // (6.4 22: the PC's trees listed)   // (6.2 21: clear doorways)   // (6.1 20: the towers)   // (5.4.0 18: the piers' swim ladders)   // (5.2.1 17: the rooms on the roofs)   // (5.0.2 16: the town on the island's own ground)   // (5.0 13: the other courses)   // (4.5 12: the rooms kept)   // (4.0 9: interiors in the shops; 4.2 10: roofs drawn once, not twice)   // (3.9.8 8: the triangle collider's triangles)   // (3.9.4 6: ladders and boardwalks; 7: kept off roads, and the PC's own)
static const char* const BUILD_ID = __DATE__ " " __TIME__;   // (game.cpp is the one translation unit: this is the build)

// ---- writing and reading the World's members ----
struct Ar {
    // reading: from p..e, and when that runs out from more() (3.6.9.1 the cache unpacks a few blocks at a time straight
    // into the world: no whole decompressed copy on the 360). left: the bytes still to come in all
    bool out; std::vector<uint8_t>* b = nullptr; const uint8_t* p = nullptr; const uint8_t* e = nullptr; bool ok = true;
    uint64_t left = 0; std::function<bool(const uint8_t*&, const uint8_t*&)> more;
    // (3.6.10.6 writing with b null only counts, so the buffer is made the right size once: grown as it went it was
    // briefly held twice over, a 99 MB request that the 360 refused. consume: each mesh is given back as it is written)
    uint64_t count = 0; bool consume = false;
    explicit Ar(std::vector<uint8_t>* o) : out(true), b(o) {}
    Ar(const uint8_t* d, size_t n) : out(false), p(d), e(d + n), left(n) {}
    void raw(void* d, size_t n) {
        if (out) { count += n; if (b) { const uint8_t* s = (const uint8_t*)d; b->insert(b->end(), s, s + n); } return; }
        if (!ok || left < n) { ok = false; memset(d, 0, n); return; }
        uint8_t* q = (uint8_t*)d; left -= n;
        while (n) {
            if (p == e && (!more || !more(p, e) || p == e)) { ok = false; memset(q, 0, n); return; }
            size_t k = std::min(n, (size_t)(e - p)); memcpy(q, p, k); p += k; q += k; n -= k;
        }
    }
    template <class T> void pod(T& v) { static_assert(std::is_trivially_copyable<T>::value, "plain data only"); raw(&v, sizeof v); }
    template <class T> void vec(std::vector<T>& v) {
        static_assert(std::is_trivially_copyable<T>::value, "plain data only");
        uint32_t n = (uint32_t)v.size(); pod(n);
        if (!out) { if (!ok || left / std::max<size_t>(1, sizeof(T)) < n) { ok = false; v.clear(); return; } v.resize(n); }
        if (n) raw(v.data(), n * sizeof(T));
    }
    void str(std::string& s) { uint32_t n = (uint32_t)s.size(); pod(n); if (!out) { if (!ok || left < n) { ok = false; return; } s.assign(n, 0); if (n) raw(&s[0], n); } else if (n) raw(&s[0], n); }
};
static const char* intern(const std::string& s) {   // (a recipe's kind: a name the build gave as a literal)
    static std::deque<std::string> pool; for (const std::string& q : pool) if (q == s) return q.c_str(); pool.push_back(s); return pool.back().c_str();
}
static void prep(Ar& a, gfx::MeshPrep& m) {
#ifdef FCF_GFX_XSDK
    a.pod(m.indexCount); uint32_t n = (uint32_t)m.chunks.size(); a.pod(n); if (!a.out) m.chunks.resize(a.ok ? std::min<uint32_t>(n, 1u << 16) : 0);
    for (auto& c : m.chunks) { a.vec(c.v); a.vec(c.i); a.pod(c.first); }
    if (!a.out) { m.done = 0; m.started = false; }
#else
    a.pod(m.nv); a.pod(m.ni); a.vec(m.v); a.vec(m.i);
#endif
}
static const char* const LABELS[] = { "terrain", "props", "small-props", "planet" };
static void world(Ar& a, World& w) {
    a.pod(w.id); a.pod(w.n); a.pod(w.preview); a.pod(w.pvX); a.pod(w.pvZ); a.pod(w.pvR); a.pod(w.flat);
    a.vec(w.lampY); a.vec(w.h); a.vec(w.hr); a.vec(w.rd); a.vec(w.ts); a.vec(w.rdi); a.vec(w.crd); a.vec(w.crdi); a.vec(w.builtNear); a.vec(w.shoreD);
    { uint32_t n = (uint32_t)w.brs.size(); a.pod(n); if (!a.out) w.brs.assign(a.ok ? std::min<uint32_t>(n, 4096) : 0, World::Branch());
      for (auto& b : w.brs) { a.vec(b.ts); a.pod(b.a); a.pod(b.b); a.pod(b.def); a.pod(b.len); a.pod(b.scale); } }
    { uint32_t n = (uint32_t)w.crs.size(); a.pod(n); if (!a.out) { w.crs.assign(a.ok ? std::min<uint32_t>(n, 8) : 0, World::Course()); w.curCourse = 0; w.brsHeld.clear(); w.tunsHeld.clear(); }
      for (auto& k : w.crs) { a.vec(k.ts); a.pod(k.kind); } }   // (5.0 the courses: kept with the main road in its place)
    a.pod(w.tunA); a.pod(w.tunB); a.pod(w.glassA); a.pod(w.glassB); a.vec(w.dryMask); a.vec(w.glassV); a.vec(w.tuns); a.pod(w.tunBr);
    a.vec(w.discs); a.vec(w.lots); a.vec(w.boxes); a.vec(w.ramps); a.vec(w.keys); a.vec(w.excl); a.vec(w.cross); a.vec(w.keyStreet);
    { uint32_t n = (uint32_t)w.recipes.size(); a.pod(n); if (!a.out) w.recipes.assign(a.ok ? std::min<uint32_t>(n, 4096) : 0, Recipe());
      for (auto& r : w.recipes) { std::string k = a.out ? std::string(r.kind ? r.kind : "") : std::string(); a.str(k); if (!a.out) r.kind = intern(k);
          a.pod(r.x); a.pod(r.z); a.pod(r.yaw); a.pod(r.speed); a.pod(r.secs); a.vec(r.wps); } }
    for (auto& g : w.grid) a.vec(g);
    a.pod(w.rng); a.pod(w.fr); a.pod(w.space); a.pod(w.hasSlime); a.pod(w.spaceFall); a.pod(w.hasPlanet); a.pod(w.hasUfo); a.pod(w.ufoAt);
    a.pod(w.cacti); a.vec(w.townBlk); a.vec(w.jumpObs); a.vec(w.keyLot); a.vec(w.patch); a.vec(w.landD); a.pod(w.slimeTris);
    a.pod(w.kinds); a.pod(w.propTris); a.pod(w.buildSum); a.pod(w.propSum); a.vec(w.neon); a.pod(w.shopTris); a.pod(w.shopRooms); a.pod(w.shopSpot); a.vec(w.facCells); a.pod(w.facTris); a.pod(w.propPc); a.pod(w.shopDoors); a.pod(w.shopDoor); a.vec(w.ladders); a.vec(w.ctris); a.pod(w.ctRock); a.pod(w.skyWalks); a.pod(w.skyWalk0);
    a.vec(w.zones); a.vec(w.idoors); a.vec(w.iswitches); a.vec(w.iprops); a.vec(w.walkIns); a.pod(w.walkInRooms); a.vec(w.roofRooms); a.vec(w.walkUps); a.vec(w.lifts); a.vec(w.treeList); a.vec(w.shopWays); a.vec(w.shafts); a.vec(w.twrs); a.vec(w.towerSpots); a.vec(w.towerStock); a.vec(w.hulls); a.vec(w.tboxes); a.vec(w.hullAt); if (!a.out && a.ok) w.hullsGrid();   // (4.5 the rooms, their doors, switches and stock, and the lobbies: a town read from the cache had none of them, its rooms lit as outdoors, blue)   // (3.7.3 the neon lights (3.7) were not kept: a track read from the cache lit none)
#ifdef FCF_XENOS_CULL
    a.pod(w.worldCells); a.pod(w.terrainLod0);
#endif
    // the meshes, as the backend uploads them
    Mesh* const M[] = { &w.terrain, &w.props, &w.water, &w.slime, &w.planetM, &w.shopIn, &w.shopGlass, &w.facade,
#ifdef FCF_XENOS_CULL
        &w.smallProps,
#endif
    };
    const int NM = (int)(sizeof M / sizeof M[0]);
    uint32_t n = (uint32_t)w.pendingUp.size(); a.pod(n);
    if (!a.out) { w.pendingUp.clear(); w.pendingAt = 0; if (!a.ok || n > 64) { a.ok = false; return; } w.pendingUp.resize(n); }
    for (auto& u : w.pendingUp) {
        int32_t which = -1, label = -1;
        if (a.out) { for (int k = 0; k < NM; k++) if (u.m == M[k]) which = k; for (int k = 0; k < 4; k++) if (u.label && !strcmp(u.label, LABELS[k])) label = k; }
        a.pod(which); a.pod(label); a.pod(u.n);
        if (!a.out) { if (which < 0 || which >= NM) { a.ok = false; return; } u.m = M[which]; u.label = label >= 0 && label < 4 ? LABELS[label] : nullptr; }
        prep(a, u.prep); if (a.out && a.b && a.consume) u.prep = gfx::MeshPrep();
    }
}

// ---- LZ4 block format, on the data with its bytes regrouped by place in each 4-byte word ----
static void shuffle(const uint8_t* s, uint8_t* d, size_t n, bool back) {
    size_t q = n / 4;
    for (size_t i = 0; i < q; i++) for (int k = 0; k < 4; k++) { if (back) d[i * 4 + k] = s[k * q + i]; else d[k * q + i] = s[i * 4 + k]; }
    for (size_t i = q * 4; i < n; i++) d[i] = s[i];
}
static void lz4(const uint8_t* src, size_t n, std::vector<uint8_t>& out) {
    out.clear(); out.reserve(n / 2 + 64);
    const int HB = 16; std::vector<int32_t> tab(1 << HB, -1);
    auto rd32 = [&](size_t i) { uint32_t v; memcpy(&v, src + i, 4); return v; };
    auto hash = [&](uint32_t v) { return (v * 2654435761u) >> (32 - HB); };
    auto len = [&](size_t l) { while (l >= 255) { out.push_back(255); l -= 255; } out.push_back((uint8_t)l); };
    size_t anchor = 0, i = 0; const size_t limit = n > 12 ? n - 12 : 0;   // (the last 12 bytes are literals: the format's end rule)
    while (i < limit) {
        uint32_t v = rd32(i); uint32_t hsh = hash(v); int32_t c = tab[hsh]; tab[hsh] = (int32_t)i;
        if (c < 0 || i - c > 65535 || rd32(c) != v) { i++; continue; }
        size_t m = 4; while (i + m < n - 5 && src[c + m] == src[i + m]) m++;
        size_t lit = i - anchor; uint8_t* tok; out.push_back(0); size_t tokAt = out.size() - 1;
        if (lit >= 15) { out[tokAt] = 15 << 4; len(lit - 15); } else out[tokAt] = (uint8_t)(lit << 4);
        out.insert(out.end(), src + anchor, src + i);
        uint16_t off = (uint16_t)(i - c); out.push_back((uint8_t)off); out.push_back((uint8_t)(off >> 8));
        size_t ml = m - 4; if (ml >= 15) { out[tokAt] |= 15; len(ml - 15); } else out[tokAt] |= (uint8_t)ml; (void)tok;
        i += m; anchor = i;
    }
    size_t lit = n - anchor; out.push_back(0); size_t tokAt = out.size() - 1;
    if (lit >= 15) { out[tokAt] = 15 << 4; len(lit - 15); } else out[tokAt] = (uint8_t)(lit << 4);
    out.insert(out.end(), src + anchor, src + n);
}
static bool unlz4(const uint8_t* s, size_t sn, uint8_t* d, size_t dn) {
    const uint8_t* se = s + sn; size_t o = 0;
    while (s < se) {
        uint8_t t = *s++; size_t lit = t >> 4;
        if (lit == 15) { uint8_t b; do { if (s >= se) return false; b = *s++; lit += b; } while (b == 255); }
        if ((size_t)(se - s) < lit || dn - o < lit) return false;
        memcpy(d + o, s, lit); s += lit; o += lit;
        if (s >= se) break;   // (the last sequence has no match)
        if (se - s < 2) return false; size_t off = s[0] | (s[1] << 8); s += 2; if (!off || off > o) return false;
        size_t m = (t & 15); if (m == 15) { uint8_t b; do { if (s >= se) return false; b = *s++; m += b; } while (b == 255); } m += 4;
        if (dn - o < m) return false;
        uint8_t* q = d + o; const uint8_t* r = q - off; for (size_t k = 0; k < m; k++) q[k] = r[k]; o += m;   // (byte by byte: a match may overlap itself)
    }
    return o == dn;
}
static uint64_t fnv(const uint8_t* p, size_t n, uint64_t h = 1469598103934665603ull) { for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ull; } return h; }
// what a track's cache file must have been built from: the build, the format, the layout, the track's definition
static uint64_t key(int id, const TrackDef& d, bool preview, bool flat) {
    if (id >= NTRACKS) id = -1;   // (the build only asks whether a track is a built-in one: a custom or server track is known by its contents, wherever it sits in the list)
    uint64_t h = fnv((const uint8_t*)BUILD_ID, strlen(BUILD_ID)); uint32_t f = FORMAT; h = fnv((const uint8_t*)&f, 4, h);
#ifdef FCF_XENOS_CULL
    h = fnv((const uint8_t*)"cells", 5, h);
#endif
#ifdef FCF_GFX_XSDK
    h = fnv((const uint8_t*)"xsdk", 4, h);
#endif
    uint8_t pf[3] = { (uint8_t)preview, (uint8_t)flat, (uint8_t)g_noGL }; h = fnv(pf, 3, h); h = fnv((const uint8_t*)&id, 4, h);   // (g_noGL: a run with no graphics keeps no meshes. id: a stock track's build can go by its place; 5.5.0 that went into the comment in 3.7.6)
    auto F = [&](const void* p, size_t n) { h = fnv((const uint8_t*)p, n, h); };
    auto V = [&](const std::vector<float>& v) { uint32_t n = (uint32_t)v.size(); F(&n, 4); if (n) F(v.data(), n * 4); };
    // (every field the build can read, in binary: a track file's text rounds them)
    V(d.ctrl); { uint32_t n = (uint32_t)d.hills.size(); F(&n, 4); for (const Gauss& g : d.hills) F(&g, sizeof g); }
    F(&d.baseH, 4); F(&d.noiseAmp, 4); F(&d.landR, 4); F(&d.cityThr, 4); F(&d.sun, sizeof d.sun); F(&d.sunCol, sizeof d.sunCol); F(&d.skyTop, sizeof d.skyTop); F(&d.skyHor, sizeof d.skyHor);
    F(&d.fogDen, 4); F(&d.seed, 4); F(&d.night, 4); { uint32_t n = (uint32_t)d.branches.size(); F(&n, 4); for (const auto& b : d.branches) V(b); }
    V(d.tunnel); V(d.cutTun); F(&d.deco, 4); F(&d.song, 4); F(&d.wx, 4); V(d.islands); F(&d.wardens, 4); F(&d.waves, 4); F(&d.theme, 4); F(&d.lapMul, 4);
    V(d.jumps); V(d.keyPts); V(d.islets); if (!d.chanW.empty()) V(d.chanW); if (!d.shoals.empty()) V(d.shoals); { bool dp = false; for (float v : d.jumpDepth) if (fabsf(v - 0.3f) > 0.001f) dp = true; if (dp && d.water) V(d.jumpDepth); } uint8_t sp = d.space; F(&sp, 1); if (d.water) { uint8_t wa = 2; F(&wa, 1); } return h;   // (3.6.10.36 water: only when set, so every other track keeps its key; 3.6.10.39 2: no trees where the car parks)   // (3.6.10.52 jumpDepth: only when one is set, so every other track keeps its key)
}

// the 360's free memory in MB (-1 elsewhere): logged round each cache read, the lowest it went
static double freeMB() {
#ifdef FCF_GFX_XSDK
    MM_QUERY_STATISTICS_RESULT st; memset(&st, 0, sizeof st); st.size = sizeof st;
    if (MmQueryStatistics(&st) == 0) return st.title.available_pages * 4096.0 / (1024 * 1024);
#endif
    return -1;
}
static double lowFree = -1; static void noteFree() { double f = freeMB(); if (f >= 0 && (lowFree < 0 || f < lowFree)) lowFree = f; }
// ---- files ----
// The packed data in blocks of BLK bytes, each regrouped and compressed on its own, so all the cores pack and unpack
// at once and each block is unpacked straight into its place (no second copy of the whole).
static const size_t BLK = 1 << 20;
struct Head { char magic[8]; uint32_t format, blocks; uint64_t key, raw, packed, sum; };
static double lastPackMs = 0, lastReadMs = 0, lastUnpackMs = 0; static size_t lastRaw = 0, lastPacked = 0;   // (the log and the tests)
// the World's data, packed: w must still hold its queue of uploads (built with deferGPU, before finishGPU)
static bool pack(World& w, uint64_t k, std::vector<uint8_t>& file, bool consume = false) {
    uint64_t t0 = prof::now(); std::vector<uint8_t> raw;
    if (consume) { w.mb = MB(); w.smallMb = MB(); }   // (the build's scratch: not part of a kept world)
    { Ar c(nullptr); world(c, w); raw.reserve((size_t)c.count); }
    { Ar a(&raw); a.consume = consume; world(a, w); }
    int nb = (int)((raw.size() + BLK - 1) / BLK); std::vector<std::vector<uint8_t>> z(nb);
    jobs::parallelFor(nb, 1, [&](int b0, int b1) {
        std::vector<uint8_t> sh(BLK);
        for (int b = b0; b < b1; b++) { size_t o = (size_t)b * BLK, n = std::min(BLK, raw.size() - o); shuffle(raw.data() + o, sh.data(), n, false); lz4(sh.data(), n, z[b]); }
    });
    noteFree(); lastRaw = raw.size();
    Head h; memset(&h, 0, sizeof h); memcpy(h.magic, "FCFTRK2", 8); h.format = FORMAT; h.blocks = (uint32_t)nb; h.key = k; h.raw = raw.size();
    std::vector<uint8_t>().swap(raw);   // (3.6.9.1 gone before the file is put together: the 360's memory)
    size_t total = 0; for (auto& q : z) total += q.size();
    file.assign(sizeof h + nb * 4u + total, 0); size_t at = sizeof h + nb * 4u;
    for (int b = 0; b < nb; b++) { uint32_t n = (uint32_t)z[b].size(); memcpy(&file[sizeof h + b * 4u], &n, 4); memcpy(&file[at], z[b].data(), n); at += n; std::vector<uint8_t>().swap(z[b]); }
    h.packed = file.size() - sizeof h; h.sum = fnv(file.data() + sizeof h, (size_t)h.packed); memcpy(file.data(), &h, sizeof h);
    lastPacked = file.size(); lastPackMs = (prof::now() - t0) * 1000.0 / prof::freq(); return true;
}
// a file's bytes into w (its build's members and its queue of uploads, deferGPU set); false: not this key, or damaged.
// file is emptied as soon as it has been unpacked (the 360's memory)
static bool lastStopped = false;   // (3.6.10.25 the last unpack was given up because another track was wanted)
static bool unpack(World& w, int id, uint64_t k, std::vector<uint8_t>& file, const std::atomic<bool>* stop = nullptr) {
    lastStopped = false;
    uint64_t t0 = prof::now(); Head h; if (file.size() < sizeof h) return false; memcpy(&h, file.data(), sizeof h);
    if (memcmp(h.magic, "FCFTRK2", 8) || h.format != FORMAT || h.key != k || h.packed != file.size() - sizeof h || h.raw > (1ull << 31)) return false;
    if ((uint64_t)h.blocks != (h.raw + BLK - 1) / BLK || (uint64_t)h.blocks * 4 > h.packed) return false;
    if (fnv(file.data() + sizeof h, (size_t)h.packed) != h.sum) return false;
    int nb = (int)h.blocks; std::vector<size_t> off(nb + 1); off[0] = sizeof h + nb * 4u;
    for (int b = 0; b < nb; b++) { uint32_t n; memcpy(&n, &file[sizeof h + b * 4u], 4); off[b + 1] = off[b] + n; }
    if (off[nb] != file.size()) return false;
    // a batch of blocks at a time (one a thread, on all of them), read straight into the world (3.6.9.1: no whole
    // decompressed copy beside the file and the world)
    const int batch = std::max(1, jobs::threads()); std::vector<uint8_t> buf((size_t)batch * BLK); int next = 0; bool good = true;
    Ar a(nullptr, 0); a.left = h.raw;
    a.more = [&](const uint8_t*& p, const uint8_t*& e) {
        if (next >= nb || !good) return false;
        if (stop && *stop) { lastStopped = true; good = false; return false; }   // (3.6.10.25 flicked on: not worth finishing)
        int b0 = next, b1 = std::min(nb, next + batch); std::atomic<bool> fine{ true };
        jobs::parallelFor(b1 - b0, 1, [&](int i0, int i1) {
            std::vector<uint8_t> sh(BLK);
            for (int i = i0; i < i1; i++) { int b = b0 + i; size_t n = std::min(BLK, (size_t)h.raw - (size_t)b * BLK);
                if (!unlz4(&file[off[b]], off[b + 1] - off[b], sh.data(), n)) { fine = false; continue; } shuffle(sh.data(), buf.data() + (size_t)i * BLK, n, true); }
        });
        noteFree(); good = fine; next = b1; if (!good) return false;
        p = buf.data(); e = buf.data() + std::min((size_t)(b1 - b0) * BLK, (size_t)h.raw - (size_t)b0 * BLK); return true;
    };
    world(a, w); noteFree();
    std::vector<uint8_t>().swap(file); std::vector<uint8_t>().swap(buf);
    if (!good || !a.ok || a.left != 0 || a.p != a.e || next != nb) return false;
    w.clearDyn(); w.id = id; w.gen = ++worldBuilds; w.def = &TRACKS[w.id]; w.mb = MB(); w.smallMb = MB(); w.deferGPU = true; w.pendingH = true; w.stopFlag = nullptr; w.loadMarks.clear();
    lastUnpackMs = (prof::now() - t0) * 1000.0 / prof::freq(); return true;
}
static bool writeFile(const std::string& path, const std::vector<uint8_t>& b) {
    std::string tmp = path + ".part"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false;
    setvbuf(f, nullptr, _IOFBF, 1 << 20);   // (3.6.10.6.1 as readFile: not 1 KB at a time)
    bool ok = fwrite(b.data(), 1, b.size(), f) == b.size(); ok = driveprobe::flushFile(f) && ok; ok = fclose(f) == 0 && ok;
    if (ok && rename(tmp.c_str(), path.c_str()) != 0) { remove(path.c_str()); ok = rename(tmp.c_str(), path.c_str()) == 0; }   // (a machine whose rename won't replace)
    if (!ok) remove(tmp.c_str()); return ok;
}
// is the file at path one for key k? (only its head is read)
static bool fresh(const std::string& path, uint64_t k) {
    FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; Head h; bool ok = fread(&h, 1, sizeof h, f) == sizeof h; fclose(f);
    return ok && !memcmp(h.magic, "FCFTRK2", 8) && h.format == FORMAT && h.key == k;
}
static bool readFile(const std::string& path, std::vector<uint8_t>& b) {
    uint64_t t0 = prof::now(); FILE* f = fopen(path.c_str(), "rb"); if (!f) return false;
    // 3.6.10.6.1 the whole file in one request, with a 1 MB buffer on the stream. It was read through the C library's
    // default buffer, about 1 KB at a time on the 360: thousands of small requests, 7 to 13 MB a second from a SATA
    // drive that does 100 (the user pointed it out; the log's read times were this code's, not the drive's)
    setvbuf(f, nullptr, _IOFBF, 1 << 20);
    b.clear(); long size = 0; if (fseek(f, 0, SEEK_END) == 0) size = ftell(f); if (size < 0) size = 0; fseek(f, 0, SEEK_SET);
    b.resize((size_t)size); size_t got = size ? fread(b.data(), 1, (size_t)size, f) : 0; b.resize(got);
    fclose(f); lastReadMs = (prof::now() - t0) * 1000.0 / prof::freq(); return true;
}

// ---- where: a folder "fcfcache" with "stock" (the built-in tracks, by number) and "remix" (a server's tracks, by
// contents) in it; where the XEX runs on the 360 (else its hard disk), beside the save file elsewhere. Not on the web
// (no threads, no drive); not in a test run that saves nothing, unless it asks (--trackcache) ----
// 3.6.10.6 whole maps are kept too, except on the 360 for now: building one only to keep it takes about 170 MB for a
// while (the world, its meshes ready to upload, the packed copy) out of 512 shared with the graphics, and the first
// console run with it ended in a crash. Previews (a third the size) are kept there; full maps wait for its memory figures
static bool fulls() {
#ifdef FCF_GFX_XSDK
    return false;
#else
    return true;
#endif
}
static bool cli = false;   // --trackcache
static int cliBudgetMB = 0;   // --cachebudget (tests)
static std::string dir; static const char* SEP = "/";
// how much of the drive it may take (3.6.9.1, the user's figures): the seven tracks always stay; a server's tracks
// go least recently used first when it is over
#if defined(FCF_GFX_XSDK)
static uint64_t BUDGET = 800ull << 20;   // (where the XEX runs, the eMMC: 800 MB; the hard disk if that fails: 4 GB of its 8+ free, init)
#elif defined(__ANDROID__) || defined(FCF_MOBILE)
static uint64_t BUDGET = 2048ull << 20;
#else
static uint64_t BUDGET = 4096ull << 20;
#endif
// remix/index.txt: one line a server track's file: its key, its size, when last used (a count), the build that wrote it
struct Entry { uint64_t key, bytes, use; };
static std::vector<Entry> remix; static uint64_t useCount = 0; static jobs::Mx mu; struct Hold { jobs::Mx& m; explicit Hold(jobs::Mx& x) : m(x) { m.lock(); } ~Hold() { m.unlock(); } };   // (the job system's lock: SDL's on Windows, where MinGW's win32 thread model has no std::mutex; 3.6.10.1)
static std::string indexPath() { return dir + SEP + "remix" + SEP + "index.txt"; }
static std::string remixPath(uint64_t k) { char b[64]; snprintf(b, sizeof b, "%sremix%s%016llx.trk", SEP, SEP, (unsigned long long)k); return dir + b; }
static uint64_t fileSize(const std::string& p) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return 0; fseek(f, 0, SEEK_END); long n = ftell(f); fclose(f); return n > 0 ? (uint64_t)n : 0; }
static void saveIndex() {   // (mu held)
    std::string t; char b[96];
    snprintf(b, sizeof b, "build %s\n", BUILD_ID); t += b;
    for (const Entry& e : remix) { snprintf(b, sizeof b, "%016llx %llu %llu\n", (unsigned long long)e.key, (unsigned long long)e.bytes, (unsigned long long)e.use); t += b; }
    std::vector<uint8_t> v(t.begin(), t.end()); std::string p = indexPath(), tmp = p + ".part";
    if (FILE* f = fopen(tmp.c_str(), "wb")) { fwrite(v.data(), 1, v.size(), f); driveprobe::flushFile(f); fclose(f); if (rename(tmp.c_str(), p.c_str())) { remove(p.c_str()); if (rename(tmp.c_str(), p.c_str())) {} } }
}
static void loadIndex() {   // a server track kept by another build of the game is of no use to this one: its files go
    std::vector<uint8_t> v; FILE* f = fopen(indexPath().c_str(), "rb"); if (!f) return;
    char line[160]; bool same = false; std::vector<Entry> old;
    while (fgets(line, sizeof line, f)) {
        if (!strncmp(line, "build ", 6)) { std::string b = line + 6; while (!b.empty() && (b.back() == '\n' || b.back() == '\r')) b.pop_back(); same = b == BUILD_ID; continue; }
        unsigned long long k, n, u; if (sscanf(line, "%llx %llu %llu", &k, &n, &u) == 3) old.push_back({ k, n, u });
    }
    fclose(f);
    if (same) { remix = old; for (const Entry& e : remix) useCount = std::max(useCount, e.use); }
    else { for (const Entry& e : old) remove(remixPath(e.key).c_str()); remix.clear(); Hold g(mu); saveIndex(); }
}
static uint64_t stockBytes() {
    uint64_t n = 0; char b[64];
    for (int t = 0; t < NTRACKS; t++) for (int p = 0; p < 2; p++) { snprintf(b, sizeof b, "%sstock%strack%d-%s.trk", SEP, SEP, t, p ? "preview" : "full"); n += fileSize(dir + b); }
    return n;
}
// a server track's file written (bytes) or read: noted as just used; over the budget, the least recently used go
static void used(uint64_t k, uint64_t bytes) {
    Hold g(mu); bool found = false;
    for (Entry& e : remix) if (e.key == k) { e.use = ++useCount; if (bytes) e.bytes = bytes; found = true; }
    if (!found) { if (!bytes) return; remix.push_back({ k, bytes, ++useCount }); }
    if (bytes) {
        uint64_t total = stockBytes(); for (const Entry& e : remix) total += e.bytes;
        while (total > BUDGET && remix.size() > 1) {
            size_t lo = 0; for (size_t i = 1; i < remix.size(); i++) if (remix[i].use < remix[lo].use) lo = i;
            if (remix[lo].key == k) break;   // (never the one just written)
            remove(remixPath(remix[lo].key).c_str()); total -= remix[lo].bytes;
            char m[120]; snprintf(m, sizeof m, "cache: over %llu MB: dropped the server track least recently used", (unsigned long long)(BUDGET >> 20)); plat::logLine(m);
            remix.erase(remix.begin() + lo);
        }
    }
    saveIndex();
}
static void init(bool noSave) {
    std::vector<std::string> roots;
#if defined(FCF_GFX_XSDK)
    (void)noSave; roots = { "game:\\", "\\Device\\Harddisk0\\Partition1\\" }; SEP = "\\";
#elif defined(__EMSCRIPTEN__)
    (void)noSave; return;
#else
    if (noSave && !cli) return;
    { std::string sp = savePath(); size_t k = sp.find_last_of("/\\"); roots = { k == std::string::npos ? "./" : sp.substr(0, k + 1) }; }
#endif
    for (const std::string& r : roots) {
        std::string d = r + "fcfcache";
        if (driveprobe::makeDir(d) && driveprobe::makeDir(d + SEP + "stock") && driveprobe::makeDir(d + SEP + "remix")) { dir = d; break; }
    }
#if defined(FCF_GFX_XSDK)
    if (!dir.empty() && dir.compare(0, 5, "game:") != 0) BUDGET = 4096ull << 20;
#endif
    if (cliBudgetMB > 0) BUDGET = (uint64_t)cliBudgetMB << 20;
    if (!dir.empty() && !fulls()) { char b[64]; for (int t = 0; t < NTRACKS; t++) { snprintf(b, sizeof b, "%sstock%strack%d-full.trk", SEP, SEP, t); remove((dir + b).c_str()); } }   // (whole maps an earlier build kept)
    char m[300];
    if (dir.empty()) snprintf(m, sizeof m, "cache: nowhere to keep built tracks (no folder could be made): they are built each time");
    else { loadIndex(); uint64_t r = 0; for (const Entry& e : remix) r += e.bytes;
        snprintf(m, sizeof m, "cache: built tracks kept in %s (up to %llu MB; the seven tracks %.0f MB, %d server tracks' files %.0f MB)", dir.c_str(),
            (unsigned long long)(BUDGET >> 20), stockBytes() / 1048576.0, (int)remix.size(), r / 1048576.0); }
    plat::logLine(m);
}
static bool on() { return !dir.empty(); }
// 3.6.10.25 the previews' files kept in memory as they are on the drive (packed), so flicking through the tracks reads
// nothing: the agreed first part of "the track layout by distance" (docs/ROADMAP.md). Seven previews are 55 to 70 MB
// packed. On the 360 one is kept only while that leaves 230 MB free, and all are let go below 200 (a race's full map
// wants the room); they come back from the drive the next time they are read
static std::vector<std::pair<std::string, std::vector<uint8_t>>> ram; static jobs::Mx ramMu; static uint64_t ramHits = 0, ramBytes = 0;
static bool ramGet(const std::string& p, std::vector<uint8_t>& out) {
    Hold h(ramMu); for (auto& e : ram) if (e.first == p) { out = e.second; ramHits++; lastReadMs = 0; return true; } return false; }
static void ramDrop() { Hold h(ramMu); ram.clear(); ram.shrink_to_fit(); ramBytes = 0; }
static void ramPut(const std::string& p, const std::vector<uint8_t>& b) {
    double f = freeMB(); if (f >= 0 && f - b.size() / 1048576.0 < 230) return;
    Hold h(ramMu); for (auto& e : ram) if (e.first == p) { ramBytes -= e.second.size(); e.second = b; ramBytes += b.size(); return; }
    ram.push_back({ p, b }); ramBytes += b.size();
}
static void ramCheck() { double f = freeMB(); if (f >= 0 && f < 200 && ramBytes) ramDrop(); }
// the built-in tracks and a server's tracks are kept; a custom track of your own is built each time (the editor
// changes it, and its file is right here)
static bool keeps(int id) { return on() && id >= 0 && id < (int)TRACKS.size() && (id < NTRACKS || TRACKS[id].fromServer) && !TRACKS[id].space; }
static std::string path(int id, uint64_t k, bool preview) {
    char b[96];
    if (id < NTRACKS) snprintf(b, sizeof b, "%sstock%strack%d-%s.trk", SEP, SEP, id, preview ? "preview" : "full");
    else return remixPath(k);   // (the key already tells preview from full)
    return dir + b;
}
}  // namespace tcache
