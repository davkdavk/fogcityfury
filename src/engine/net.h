// net.h - multiplayer wire protocol and UDP helpers. Shared by the game client and the dedicated server.
// No SDL or OpenGL here: the server builds from this and server.cpp alone. See docs/NETWORK.md.
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>
#include <unistd.h>
#endif
#ifdef FCF_GFX_XSDK
#include "xsdk/thread.h"
#include "xsdk/net.h"
#include "xsdk/log.h"
#include <errno.h>
#endif

namespace net {
const uint32_t MAGIC = 0x59464346;   // bytes "FCFY"
const uint16_t PROTO = 16;           // bump when any struct below changes, a flag bit gains a meaning, or the towns or the fog's clock do (16: 6.5 two more islands' bunkers; 15: 6.4 the bunkers in the hillsides; 14: 6.2 longer rounds, the glowing chest; 13: 6.1 the walk-in buildings; 12: 5.0 the battle royale)
const int MAXP = 10, DEFPORT = 27015, NAMELEN = 16, TRACKS = 7, CARS = 32, PAINTS = 8;   // (CARS: the most car ids on the wire; a car this game does not have is shown as car 0. 2.9.8.6: 32, for cars added with fcf_car.py)
// SPACE: the track id of the secret space track (every game builds it itself). A player who parks under the golden UFO
// on a roam server sends C_SPACE (a bare Header): ten seconds later everyone races in space, then it is back to roaming
const uint8_t SPACE = 255;
const int MAXCT = 24, TRACKFILE_MAX = 8192, CHUNK = 1024;   // custom tracks a server can rotate (track ids TRACKS and up); a track file's size limit; bytes in one S_TRACK piece
const int MINIS = 4, HITS = 8;                               // online roam: mini Wardens at most; hits on them the server keeps re-sending
const int BOTS = 4;   // computer-driven cars the server adds to a race, at most. The server has no map: one player's game (the host) drives them
const int SD_FIGHT = 5, SD_DROPS = 12, SD_SLOW_KIND = 5;   // the showdown: fighters (the podium), pick-ups at most, the kind of pick-up (the grenade launcher) that takes three times as long to come back

enum Type : uint8_t {
    C_JOIN = 1,
    C_STATE = 2,
    C_LEAVE = 3,
    C_QUERY = 4,
    C_FOOT = 5,
    C_SDSETUP = 6,
    C_BOTS = 7,
    C_BOTFOOT = 8,
    C_MINIS = 9,
    C_MINIHIT = 10,
    C_TRACK = 11,
    C_VOTE = 12,
    C_SPACE = 13,
    S_WELCOME = 16,
    S_SNAPSHOT = 17,
    S_REJECT = 18,
    S_INFO = 19,
    S_SHOWDOWN = 20,
    S_TRACK = 21,
    S_ROAM = 22,
    S_VOTE = 23,
    S_EVENTS = 24,  // the current track's event file (events.h), in pieces like S_TRACK: online races play its scripted events
    C_BRME = 40, C_BRBOTS = 41, S_BR = 48, S_BRNAMES = 49   // 5.0 the battle royale online (below: BrMe, BrBots, BrState, BrNames; from Pub Dick's BG)
};
enum Phase : uint8_t { LOBBY = 0, COUNTDOWN = 1, RACE = 2, RESULTS = 3, SHOWDOWN = 4, ROAM = 5 };   // ROAM: a roam server (--roam): everyone drives and walks the island together, no laps   // SHOWDOWN comes between RACE and RESULTS
enum SdStage : uint8_t { SD_DRIVE = 0, SD_PREP = 1, SD_LIVE = 2, SD_OVER = 3 };            // the drive to the ring; the countdown once all are in it; the fight; the winner
enum FootFlags : uint8_t { FF_ON = 1, FF_ALIVE = 2, FF_AIM = 4, FF_ROLL = 8, FF_SPRINT = 16, FF_ARRIVED = 32, FF_GIB = 64, FF_RELOAD = 128 };   // (FF_RELOAD, 2.7: reloading; only drawn, so an older game that ignores it plays the same)   // FF_ON: out of the car. FF_ARRIVED: their car is inside the ring. FF_GIB: a grenade blew them apart
enum MoveBits : uint8_t { MV_CROUCH = 1, MV_SLIDE = 2, MV_MANTLE = 4 };   // 2.8 FootState::move: how they stand (y is sent already, so a jump shows by itself)
const uint8_t NOBODY = 255;
const float
        SD_SITE_WAIT = 4,
        SD_DRIVE_MAX = 90, SD_PREP_LEN = 20, SD_OVER_LEN = 6.5f, SD_RESPAWN = 15, SD_RING0 = 52, SD_RING_MID = 30, SD_RING_END = 15, SD_SHRINK = 50,
        SD_MAX_FIGHT = 180,
        SD_CLOSE_MAX =
                2.0f; // SD_CLOSE_MAX: the fastest the ring may close (m/s), well under a runner's 5.2, so anyone can still make it in; how long the server waits for the winner's game to choose the place; the longest the drive may take, the countdown, the winner's moment, how long a taken pick-up stays away (seconds); ring radii in metres
enum Flags : uint8_t { F_READY = 1, F_BRAKING = 2, F_DEAD = 4, F_FINISHED = 8, F_NITRO = 16, F_RACING = 32, F_BOT = 64, F_HOST = 128 };
// From a game (C_STATE) bit 32 means instead: about to build a track and go quiet for a while (seconds on the 360). The
// server then waits LOAD_GRACE seconds for it rather than dropping it after --timeout
const uint8_t F_LOADING = 32; const double LOAD_GRACE = 30;   // the last three are set by the server only. F_BOT: computer-driven. F_HOST: this player's game drives the bots
enum RejectReason : uint8_t { R_FULL = 1, R_VERSION = 2 };

// All integers little-endian, floats IEEE-754, structs packed. Every packet starts with Header. A big-endian host
// turns packets round in sendTo and recvFrom (turnPacket, below).
#pragma pack(push, 1)
struct Header { uint32_t magic; uint16_t proto; uint8_t type; uint8_t id; };            // id: sender's player id (0xFF before it has one)
struct CarState {                                                                        // 56 bytes
    float x, y, z, vx, vy, vz, yaw, pitch, roll, steer;
    uint8_t car, paint, flags, lap; uint16_t cp; float progress, finishT;                // progress: metres along the track incl. laps
    uint8_t hitId, hitSeq;                                                               // rockets: hitSeq goes up each time this player's rocket hits player hitId
};
#pragma pack(pop)
// A car state from the network is used only if its numbers are sane: a garbled or hostile packet must not put
// NaN or 1e30 into the game, where some loop (wrapPi, a lap count) could then never end.
inline bool saneF(float v, float lim) { return v == v && v > -lim && v < lim; }
inline bool sane(const CarState& s) {
    const float P = 1e5f, V = 2000, A = 1e3f;
    return saneF(s.x, P) && saneF(s.y, P) && saneF(s.z, P) && saneF(s.vx, V) && saneF(s.vy, V) && saneF(s.vz, V) && saneF(s.yaw, A) && saneF(s.pitch, A) &&
           saneF(s.roll, A) && saneF(s.steer, A) && saneF(s.progress, 1e7f) && saneF(s.finishT, 1e7f);
}
#pragma pack(push, 1)
struct Join { Header h; char name[NAMELEN]; uint8_t car, paint; };
struct State { Header h; uint32_t seq; CarState s; uint8_t have, pad[3]; };   // have: the custom track this game has (its id), 255 none
struct Welcome { Header h; uint8_t yourId, track, laps, phase, weather; };
struct PlayerSnap { uint8_t id, place; char name[NAMELEN]; CarState s; };                // place: 1-based, by the server
struct Snapshot { Header h; uint32_t tick; uint8_t phase, track, laps, count, weather; float phaseT; PlayerSnap p[MAXP]; };
struct Reject { Header h; uint8_t reason; };
// The showdown. Each fighter's own game simulates them and reports this 30 times a second; the server relays it.
// Health is the victim's to keep: a shooter only reports how much damage it has dealt to each fighter in total
// (dealt[], tenths of a point, by slot), and each victim takes the increase off itself. claim is a bit for every
// pick-up this fighter is standing on right now; the server gives each pick-up to the first claim it sees, and puts
// it back SD_RESPAWN seconds later. The fighters report from the moment the showdown starts, while still driving.
struct FootState {                                                                       // 40 bytes
    float x, y, z, vx, vz, yaw;
    uint8_t hp, armour, gun, flags, fireSeq, target, killedBy, move;                     // fireSeq goes up with every shot; target, killedBy: a slot or NOBODY; move: MoveBits
    uint16_t dealt[SD_FIGHT]; uint16_t claim;
};
struct Foot { Header h; uint32_t seq; FootState s; };                                    // C_FOOT
// The bots, from the host's game: their cars during the race (and the drive to the ring), their bodies in the showdown
struct BotCar { uint8_t id; CarState s; };
struct Bots { Header h; uint32_t seq; uint8_t n; BotCar b[BOTS]; };                      // C_BOTS
struct BotFootOne { uint8_t slot; FootState s; };
struct BotFoot { Header h; uint32_t seq; uint8_t n; BotFootOne f[SD_FIGHT]; };           // C_BOTFOOT
struct SdDrop { float x, y, z; uint8_t kind, owner; };                                   // kind: a gun number, then medkit, armour. owner: the slot that took it, or NOBODY
struct SdSetup { Header h; uint8_t n; float site[3]; SdDrop d[SD_DROPS]; };              // C_SDSETUP: the race winner's game chooses the place and lays out the pick-ups (it knows the ground)
enum SiteKind : uint8_t { SITE_UNKNOWN = 0, SITE_ROAD = 1, SITE_POINT = 2 };             // not chosen yet; on the road, site[0] of the way round the lap; the point site[0..2]
struct Showdown {                                                                        // S_SHOWDOWN, 20 times a second while the phase is SHOWDOWN
    Header h; uint32_t tick; uint8_t stage; float stageT, ring, site[3]; uint8_t siteKind;   // stageT: seconds into this stage; ring: its radius now; site: where it is (see SiteKind)
    uint8_t fighter[SD_FIGHT], place[SD_FIGHT], kills[SD_FIGHT], winner, ndrops;         // fighter: player ids by slot (podium order) or NOBODY; place: 0 while still standing
    FootState f[SD_FIGHT]; SdDrop d[SD_DROPS];
};
// Server browser: anyone may ask a server what it is running, without joining. The question is padded to be longer
// than the answer, so a server cannot be used to flood a forged address. Answered whatever the asker's protocol.
// Custom tracks: the server sends the track file (the .fcft text) in pieces to every game that does not have it yet
// (State::have). The game puts it together, checks crc, and builds it like a track of its own.
struct TrackChunk { Header h; uint8_t track, chunk, nchunks, pad; uint16_t len, total; uint32_t crc; char data[CHUNK]; };   // S_TRACK, and C_TRACK (a player sharing a track of their own: "track" is not used)
// Online roam. One game (the host, like the bots' driver) runs the mini Wardens and reports them; anyone who hits one
// reports the hit (the server keeps re-sending the last HITS to everyone; the host takes each once, by seq). Every game
// reports its player on foot (C_FOOT); the server sends all of it 15 times a second (S_ROAM).
struct MiniState { uint16_t uid; uint8_t alive, target, fireSeq, killedBy, rammed, flags; float x, y, z, yaw, vx, vy, vz; uint8_t hp, gun, paint, pad; };   // 40 bytes. target/killedBy: a player id or NOBODY. flags: 1 jetting, 2 aiming
struct MiniHit { uint16_t seq, uid; uint8_t by, kind; uint16_t dmg; };                                  // kind: 0 a punch, 1 run down (dmg in tenths)
struct Minis { Header h; uint32_t seq; uint8_t n, pad[3]; MiniState m[MINIS]; };                       // C_MINIS
struct MiniHitMsg { Header h; MiniHit hit; };
// A player shared a track (C_TRACK): the lobby votes on it. The server sends S_VOTE four times a second while the vote
// is open (open 1) and a few times when it closes (open 0, passed 0/1); each game answers with C_VOTE until it closes.
// Older games ignore both and simply follow the lobby onto the track if it passes.
struct Vote { Header h; uint8_t track, by, yes, no, open, passed, voters, npts; float left; char name[24]; int16_t pts[120]; };   // S_VOTE. track: the shared track's id; by: who shared it; pts: its road's control points (x, z in metres; npts of them), for a preview map
struct VoteMsg { Header h; uint8_t track, answer, pad[2]; };                                              // C_VOTE. answer: 1 yes, 2 no                                                          // C_MINIHIT
struct RoamFoot { uint8_t id, on, pad[2]; FootState s; };                                               // on: 1 if that player is out of the car
struct Roam { Header h; uint32_t tick; uint8_t nfeet, nminis, nhits, pad; RoamFoot f[MAXP]; MiniState m[MINIS]; MiniHit hits[HITS]; };   // S_ROAM
inline uint32_t crc32(const void* data, int n) { const uint8_t* p = (const uint8_t*)data; uint32_t c = 0xFFFFFFFFu; for (int i = 0; i < n; i++) { c ^= p[i]; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1))); } return ~c; }
struct Query { Header h; uint32_t nonce; uint8_t pad[36]; };                             // 48 bytes
struct Info { Header h; uint32_t nonce; uint8_t track, laps, phase, weather, count, maxp; char name[24]; };   // 42 bytes; h.proto is the server's
#pragma pack(pop)

// ---- 5.0 the battle royale online (brserver.cpp, from Pub Dick's BG) ----
// Up to BR_MAX people; a match has BR_MAX places, and the ones nobody has are bots. The server keeps the lobby, starts
// a match (its seed, island and weather), keeps its clock, says who is in which place, who is down and in what order,
// hands out each crate to the first game that claims it, and calls the winner. Every game builds the same plane line,
// crates, circles of fog and supply drops from the seed (br.h, grng seeded), and moves the fog by the server's clock.
// Each game runs its own player (and the host's game, the bots: BrState::host) and reports it 30 times a second;
// health is the victim's to keep: a game reports the damage its fighters have dealt to each place in total (tenths),
// the server adds up what each place has taken (BrSlot::taken), and the victim's game takes the increase off.
// The query (C_QUERY / S_INFO), join (C_JOIN / S_WELCOME / S_REJECT) and leave (C_LEAVE) are the same as the racing
// server's; Info::phase is a BrStage and Info::track the island.
// Things a game can claim (the first claim gets each), by number: crates from 0, the medkits and armour lying about from
// BR_LOOT, what a fighter drops when downed from BR_BODY (BR_BODY + place * 8 + k)
const int BR_MAX = 25, BR_CRATEBYTES = 112, BR_GRANTS = 16, BR_BOTPACK = 8, BR_PORT = 27019, BR_LOOT = 384, BR_SHOP = 512, BR_BODY = 640;   // (5.0 BR_SHOP: the rounds in the shops)
const uint8_t BR_BOT = 255, BR_EMPTY = 254;   // BrSlot::pid: a bot, nobody
enum BrStage : uint8_t { BR_LOBBY = 0, BR_MATCH = 1, BR_OVER = 2 };
#pragma pack(push, 1)
struct BrFoot {                                                                          // 38 bytes
    float x, y, z, vx, vy, vz, yaw;
    uint8_t hp, armour, gun, flags, fireSeq, target, move, air;                          // flags: FootFlags; target: a place or NOBODY; air: br.h's Ph (0 in the plane .. 3 on the ground)
    uint8_t guns;                                                                        // a bit for each gun carried (what they drop when downed)
    uint8_t veh;                                                                         // 0.62 the vehicle they are in (br.h vehs: its number + 1), 0 on foot. In a car x..yaw are the car's
};
struct BrMe { Header h; uint32_t seq; uint8_t killedBy, ready, voteI, voteM; uint16_t claim, pad2; BrFoot s; uint16_t dealt[BR_MAX]; uint16_t domScore[2]; };   // (5.0 domScore: domination's score, from the host's game)   // C_BRME, from each game. claim: a crate it stands at (0xFFFF none); killedBy: the place that downed it
struct BrBotOne { uint8_t slot, killedBy; uint16_t claim; BrFoot s; uint16_t dealt[BR_MAX]; };                                       // 92 bytes
struct BrBots { Header h; uint32_t seq; uint8_t n, pad[3]; BrBotOne b[BR_BOTPACK]; };                                                 // C_BRBOTS, from the host's game, a few packets for all its bots
struct BrSlot { uint8_t pid, place, kills, hitBy; uint32_t taken; BrFoot s; uint8_t gaunt, partner; };   // 48 bytes. (5.0 gaunt: 0, 1 waiting in the gauntlet, 2 in its duel with partner) pid: the person in this place (a player id), BR_BOT or BR_EMPTY; place: 0 while standing; hitBy: who last hurt them
struct BrGrant { uint16_t crate; uint8_t slot, pad; };
struct BrState {                                                                         // S_BR, 20 times a second
    Header h; uint32_t tick, seed; uint8_t stage, track, weather, players, alive, winner, host, people;   // host: the player id whose game runs the bots; winner: a place or NOBODY
    float matchT, lobbyT; uint16_t ngrants; uint8_t mode, pad;   // (5.0 mode: 0 the battle royale, 1 domination)                                         // lobbyT: seconds to the drop (-1: waiting for players); ngrants: crates given out this match (the last BR_GRANTS are here)
    uint8_t opened[BR_CRATEBYTES]; BrGrant g[BR_GRANTS]; BrSlot p[BR_MAX];
    uint16_t domScore[2]; uint8_t domWinner, duelNo, pad3[2];   // (5.0 domination's score and winning side (NOBODY: none yet); the gauntlet's duels so far)
};
struct BrNames { Header h; uint32_t seed; uint8_t paint[BR_MAX], ready[BR_MAX]; char name[BR_MAX][NAMELEN]; uint8_t voteI[BR_MAX], voteM[BR_MAX]; uint8_t canVoteI, canVoteM, pad[2]; };   // (5.0 the lobby's votes: each player's island (0 none, 1..4) and mode (0 none, 1 the battle royale, 2 domination); whether the server takes them)   // S_BRNAMES, once a second: who is in each place (in the lobby: each player id)
#pragma pack(pop)
// phaseT: LOBBY -> seconds until auto-start (-1 = waiting for everyone to be ready); COUNTDOWN -> seconds to the green light;
//         RACE -> race time so far; RESULTS -> seconds until the next lobby.

inline Header header(Type t, uint8_t id) { Header h; h.magic = MAGIC; h.proto = PROTO; h.type = t; h.id = id; return h; }
inline bool valid(const void* data, int len, int minLen) { if (len < minLen || len < (int)sizeof(Header)) return false; Header h; memcpy(&h, data, sizeof h); return h.magic == MAGIC; }

// ---- the few places where Winsock and BSD sockets differ ----
#if defined(__EMSCRIPTEN__)
// 3.0 the browser: no UDP in a web page. Each server is reached over a WebSocket instead,
// wss://HOST/fcf/lobby/PORT (the page can set Module.fcfLobbyUrl), which the site's web server passes to
// fogcityfury-wsbridge beside the lobbies, and that to the lobby's UDP port. A "socket" here is a handle to a set of
// WebSockets, one per server it has sent to; an address is a host number (net::resolve's table) and a port. The same
// packets go both ways, one per WebSocket message.
}
#include <emscripten.h>
EM_JS(int, fcfWsOpen, (), {
    var n = Module.fcfNet || (Module.fcfNet = { socks: {}, next: 1, hosts: [] }); var id = n.next++; n.socks[id] = { ws: {}, q: [] }; return id;
});
EM_JS(int, fcfWsHost, (const char* h), {
    var n = Module.fcfNet || (Module.fcfNet = { socks: {}, next: 1, hosts: [] }); var s = UTF8ToString(h);
    var i = n.hosts.indexOf(s); if (i < 0) { n.hosts.push(s); i = n.hosts.length - 1; } return i + 1;
});
EM_JS(void, fcfWsSend, (int id, int host, int port, const void* data, int len), {
    var n = Module.fcfNet; var s = n && n.socks[id]; if (!s || host < 1 || host > n.hosts.length) return;
    var key = host + ':' + port; var w = s.ws[key];
    if (!w || w.readyState > 1) {
        if (w && Date.now() - w.fcfT < 2000) return;   // (a lobby that did not answer: try again every 2 s, not every packet)
        var tpl = Module.fcfLobbyUrl || ((location.protocol == 'https:' ? 'wss' : 'ws') + '://{host}/fcf/lobby/{port}');
        try { w = new WebSocket(tpl.replace('{host}', n.hosts[host - 1]).replace('{port}', port)); } catch (e) { return; }
        w.binaryType = 'arraybuffer'; w.fcfT = Date.now(); w.fcfOut = []; s.ws[key] = w;
        w.onopen = function () { for (var i = 0; i < w.fcfOut.length; i++) w.send(w.fcfOut[i]); w.fcfOut = []; };
        w.onmessage = function (e) { if (s.q.length < 1024 && e.data instanceof ArrayBuffer) s.q.push([host, port, new Uint8Array(e.data)]); };
        w.onerror = function () {};
    }
    var b = HEAPU8.slice(data, data + len);
    if (w.readyState == 1) w.send(b); else if (w.fcfOut.length < 32) w.fcfOut.push(b);
});
EM_JS(int, fcfWsRecv, (int id, void* buf, int cap, int* host, int* port), {
    var n = Module.fcfNet; var s = n && n.socks[id]; if (!s || !s.q.length) return -1;
    var m = s.q.shift(); var len = Math.min(cap, m[2].length); HEAPU8.set(m[2].subarray(0, len), buf);
    HEAP32[host >> 2] = m[0]; HEAP32[port >> 2] = m[1]; return len;
});
EM_JS(void, fcfWsClose, (int id), {
    var n = Module.fcfNet; var s = n && n.socks[id]; if (!s) return;
    for (var k in s.ws) { try { s.ws[k].close(); } catch (e) {} } delete n.socks[id];
});
namespace net {
inline void init() {}
inline void closeSock(int s) { fcfWsClose(s); }
inline void sleepMs(int ms) { emscripten_sleep((unsigned)ms); }
inline int openUdp(int) { return fcfWsOpen(); }
inline bool resolve(const char* hostport, sockaddr_in& out) {
    char host[128]; snprintf(host, sizeof host, "%s", hostport); int port = DEFPORT;
    char* c = strrchr(host, ':'); if (c) { *c = 0; port = atoi(c + 1); if (port <= 0 || port > 65535) return false; }
    memset(&out, 0, sizeof out); out.sin_family = AF_INET; out.sin_addr.s_addr = (uint32_t)fcfWsHost(host[0] ? host : "127.0.0.1"); out.sin_port = htons((uint16_t)port);
    return true;
}
#elif defined(_WIN32)
inline void init() { static bool done = false; if (!done) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); done = true; } }
inline void closeSock(int s) { closesocket((SOCKET)s); }
inline void sleepMs(int ms) { Sleep((DWORD)ms); }
inline void prepare(int s) {
    u_long nb = 1; ioctlsocket((SOCKET)s, FIONBIO, &nb);
    DWORD off = 0, ret = 0; WSAIoctl((SOCKET)s, _WSAIOW(IOC_VENDOR, 12), &off, sizeof off, nullptr, 0, &ret, nullptr, nullptr);   // SIO_UDP_CONNRESET off: an ICMP "port unreachable" must not break recvfrom
}
#elif defined(FCF_GFX_XSDK)
#include <pthread.h>
inline void init() {
    static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER; static bool started = false, ipLogged = false;
    pthread_mutex_lock(&mutex);
    if (!started) {
        started = true; uint32_t link = 0; int error = xsdk_net_link(&link);
        if (error) xsdk_log_write("net: xsdk_net_link failed: %d", error);
        else xsdk_log_write("net: Ethernet link=0x%08X", (unsigned)link);
    }
    if (!ipLogged) {
        struct in_addr ip; int error = xsdk_net_address(&ip);
        if (!error) {
            char text[INET_ADDRSTRLEN];
            if (inet_ntop(AF_INET, &ip, text, sizeof text)) xsdk_log_write("net: console IP %s", text);
            else xsdk_log_write("net: console IP format failed: %d", errno);
            ipLogged = true;
        } else if (error != EAGAIN) { xsdk_log_write("net: console IP unavailable: %d", error); ipLogged = true; }
    }
    pthread_mutex_unlock(&mutex);
}
inline void closeSock(int s) { if (s >= 0) close(s); }
inline void sleepMs(int ms) { xsdk_thread_sleep((uint32_t)ms); }
inline void prepare(int s) {
    int flags = fcntl(s, F_GETFL, 0);
    if (flags < 0 || fcntl(s, F_SETFL, flags | O_NONBLOCK) < 0) xsdk_log_write("net: non-blocking socket setup failed: %d", errno);
}
#else
inline void init() {}
inline void closeSock(int s) { close(s); }
inline void sleepMs(int ms) { usleep((useconds_t)ms * 1000); }
inline void prepare(int s) { int one = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one); fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
#endif

#ifndef __EMSCRIPTEN__
inline int openUdp(int port) {   // port 0 = any (client). Non-blocking. Returns -1 on failure.
    init(); int s = (int)socket(AF_INET, SOCK_DGRAM, 0); if (s < 0) return -1;
    prepare(s);
    sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_ANY); a.sin_port = htons((uint16_t)port);
    if (bind(s, (sockaddr*)&a, sizeof a) != 0) { closeSock(s); return -1; }
    return s;
}
// "host", "host:port" or "1.2.3.4:port"
inline bool resolve(const char* hostport, sockaddr_in& out) {
    init(); char host[128]; snprintf(host, sizeof host, "%s", hostport); int port = DEFPORT;
    char* c = strrchr(host, ':'); if (c) { *c = 0; port = atoi(c + 1); if (port <= 0 || port > 65535) return false; }
    addrinfo hints; memset(&hints, 0, sizeof hints); hints.ai_family = AF_INET; hints.ai_socktype = SOCK_DGRAM; addrinfo* res = nullptr;
    int error = getaddrinfo(host[0] ? host : "127.0.0.1", nullptr, &hints, &res);
    if (error != 0 || !res) {
#ifdef FCF_GFX_XSDK
        xsdk_log_write("net: getaddrinfo(%s) failed: %d", host, error);
#endif
        return false;
    }
    memcpy(&out, res->ai_addr, sizeof out); out.sin_port = htons((uint16_t)port); freeaddrinfo(res);
#ifdef FCF_GFX_XSDK
    char text[INET_ADDRSTRLEN];
    if (inet_ntop(AF_INET, &out.sin_addr, text, sizeof text)) xsdk_log_write("net: resolved %s -> %s:%d", host, text, port);
#endif
    return true;
}
#endif
// ---- byte order: on the wire every integer and float is little-endian, as the PC and Android keep them ----
// A big-endian machine (the Xbox 360) turns each packet round as it goes out and as it comes in, here and nowhere
// else: every packet passes through sendTo and recvFrom. Turning round is its own inverse, so one walker does both.
// Arrays are walked only as far as the packet's length reaches (a snapshot carries `count` players, not MAXP).
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
const bool BIG_ENDIAN_HOST = true;
#else
const bool BIG_ENDIAN_HOST = false;
#endif
inline void turn16(uint8_t* p) { uint8_t t = p[0]; p[0] = p[1]; p[1] = t; }
inline void turn32(uint8_t* p) { uint8_t t = p[0]; p[0] = p[3]; p[3] = t; t = p[1]; p[1] = p[2]; p[2] = t; }
inline void turn32s(uint8_t* p, int n) { for (int i = 0; i < n; i++) turn32(p + 4 * i); }
#define FCF_AT(T, f) ((int)offsetof(T, f))
inline void turnHeader(uint8_t* p) { turn32(p + FCF_AT(Header, magic)); turn16(p + FCF_AT(Header, proto)); }
inline void turnCar(uint8_t* p) {
    turn32s(p + FCF_AT(CarState, x), 10);   // x y z vx vy vz yaw pitch roll steer
    turn16(p + FCF_AT(CarState, cp)); turn32(p + FCF_AT(CarState, progress)); turn32(p + FCF_AT(CarState, finishT));
}
inline void turnFoot(uint8_t* p) {
    turn32s(p + FCF_AT(FootState, x), 6);   // x y z vx vz yaw
    for (int i = 0; i < SD_FIGHT; i++) turn16(p + FCF_AT(FootState, dealt) + 2 * i);
    turn16(p + FCF_AT(FootState, claim));
}
inline void turnDrop(uint8_t* p) { turn32s(p + FCF_AT(SdDrop, x), 3); }
inline void turnMini(uint8_t* p) { turn16(p + FCF_AT(MiniState, uid)); turn32s(p + FCF_AT(MiniState, x), 7); }
inline void turnBrFoot(uint8_t* p) { turn32s(p, 7); }
inline void turnBrDealt(uint8_t* p) { for (int i = 0; i < BR_MAX; i++) turn16(p + 2 * i); }
inline void turnHit(uint8_t* p) { turn16(p + FCF_AT(MiniHit, seq)); turn16(p + FCF_AT(MiniHit, uid)); turn16(p + FCF_AT(MiniHit, dmg)); }
// each element of an array at `at`, `size` bytes apart, as many as fit in the packet's len and `most`
template <class F> inline void turnEach(uint8_t* p, int len, int at, int size, int most, F f) {
    for (int i = 0; i < most && at + (i + 1) * size <= len; i++) f(p + at + i * size);
}
inline void turnPacket(uint8_t* p, int len) {
    if (len < (int)sizeof(Header)) return;
    const uint8_t type = p[FCF_AT(Header, type)];
    turnHeader(p);
    auto has = [&](int end) { return len >= end; };
    switch (type) {
    case C_STATE: if (has(sizeof(State))) { turn32(p + FCF_AT(State, seq)); turnCar(p + FCF_AT(State, s)); } break;
    case C_FOOT: if (has(sizeof(Foot))) { turn32(p + FCF_AT(Foot, seq)); turnFoot(p + FCF_AT(Foot, s)); } break;
    case C_QUERY: if (has(FCF_AT(Query, nonce) + 4)) turn32(p + FCF_AT(Query, nonce)); break;
    case S_INFO: if (has(FCF_AT(Info, nonce) + 4)) turn32(p + FCF_AT(Info, nonce)); break;
    case C_SDSETUP:
        if (has(FCF_AT(SdSetup, d))) turn32s(p + FCF_AT(SdSetup, site), 3);
        turnEach(p, len, FCF_AT(SdSetup, d), sizeof(SdDrop), SD_DROPS, turnDrop); break;
    case C_BOTS:
        if (has(FCF_AT(Bots, n))) turn32(p + FCF_AT(Bots, seq));
        turnEach(p, len, FCF_AT(Bots, b), sizeof(BotCar), BOTS, [](uint8_t* e) { turnCar(e + FCF_AT(BotCar, s)); }); break;
    case C_BOTFOOT:
        if (has(FCF_AT(BotFoot, n))) turn32(p + FCF_AT(BotFoot, seq));
        turnEach(p, len, FCF_AT(BotFoot, f), sizeof(BotFootOne), SD_FIGHT, [](uint8_t* e) { turnFoot(e + FCF_AT(BotFootOne, s)); }); break;
    case S_SNAPSHOT:
        if (has(FCF_AT(Snapshot, p))) { turn32(p + FCF_AT(Snapshot, tick)); turn32(p + FCF_AT(Snapshot, phaseT)); }
        turnEach(p, len, FCF_AT(Snapshot, p), sizeof(PlayerSnap), MAXP, [](uint8_t* e) { turnCar(e + FCF_AT(PlayerSnap, s)); }); break;
    case S_SHOWDOWN:
        if (has(FCF_AT(Showdown, siteKind))) { turn32(p + FCF_AT(Showdown, tick)); turn32(p + FCF_AT(Showdown, stageT)); turn32(p + FCF_AT(Showdown, ring)); turn32s(p + FCF_AT(Showdown, site), 3); }
        turnEach(p, len, FCF_AT(Showdown, f), sizeof(FootState), SD_FIGHT, turnFoot);
        turnEach(p, len, FCF_AT(Showdown, d), sizeof(SdDrop), SD_DROPS, turnDrop); break;
    case C_TRACK:
    case S_EVENTS:
    case S_TRACK: if (has(FCF_AT(TrackChunk, data))) { turn16(p + FCF_AT(TrackChunk, len)); turn16(p + FCF_AT(TrackChunk, total)); turn32(p + FCF_AT(TrackChunk, crc)); } break;
    case C_MINIS:
        if (has(FCF_AT(Minis, n))) turn32(p + FCF_AT(Minis, seq));
        turnEach(p, len, FCF_AT(Minis, m), sizeof(MiniState), MINIS, turnMini); break;
    case C_MINIHIT: if (has(sizeof(MiniHitMsg))) turnHit(p + FCF_AT(MiniHitMsg, hit)); break;
    case S_VOTE: if (has(sizeof(Vote))) { turn32(p + FCF_AT(Vote, left)); for (int k = 0; k < 120; k++) turn16(p + FCF_AT(Vote, pts) + 2 * k); } break;
    case S_ROAM:
        if (has(FCF_AT(Roam, nfeet))) turn32(p + FCF_AT(Roam, tick));
        turnEach(p, len, FCF_AT(Roam, f), sizeof(RoamFoot), MAXP, [](uint8_t* e) { turnFoot(e + FCF_AT(RoamFoot, s)); });
        turnEach(p, len, FCF_AT(Roam, m), sizeof(MiniState), MINIS, turnMini);
        turnEach(p, len, FCF_AT(Roam, hits), sizeof(MiniHit), HITS, turnHit); break;
    case C_BRME: if (has(sizeof(BrMe))) { turn32(p + FCF_AT(BrMe, seq)); turn16(p + FCF_AT(BrMe, claim)); turn16(p + FCF_AT(BrMe, domScore)); turn16(p + FCF_AT(BrMe, domScore) + 2); turnBrFoot(p + FCF_AT(BrMe, s)); turnBrDealt(p + FCF_AT(BrMe, dealt)); } break;
    case C_BRBOTS:
        if (has(FCF_AT(BrBots, n))) turn32(p + FCF_AT(BrBots, seq));
        turnEach(p, len, FCF_AT(BrBots, b), sizeof(BrBotOne), BR_BOTPACK, [](uint8_t* e) { turn16(e + FCF_AT(BrBotOne, claim)); turnBrFoot(e + FCF_AT(BrBotOne, s)); turnBrDealt(e + FCF_AT(BrBotOne, dealt)); }); break;
    case S_BR:
        if (has(FCF_AT(BrState, opened))) { turn32(p + FCF_AT(BrState, tick)); turn32(p + FCF_AT(BrState, seed)); turn32(p + FCF_AT(BrState, matchT)); turn32(p + FCF_AT(BrState, lobbyT)); turn16(p + FCF_AT(BrState, ngrants)); }
        turnEach(p, len, FCF_AT(BrState, g), sizeof(BrGrant), BR_GRANTS, [](uint8_t* e) { turn16(e + FCF_AT(BrGrant, crate)); });
        turnEach(p, len, FCF_AT(BrState, p), sizeof(BrSlot), BR_MAX, [](uint8_t* e) { turn32(e + FCF_AT(BrSlot, taken)); turnBrFoot(e + FCF_AT(BrSlot, s)); });
        if (has(FCF_AT(BrState, domWinner))) { turn16(p + FCF_AT(BrState, domScore)); turn16(p + FCF_AT(BrState, domScore) + 2); } break;
    case S_BRNAMES: if (has(FCF_AT(BrNames, paint))) turn32(p + FCF_AT(BrNames, seed)); break;
    default: break;   // C_JOIN, C_LEAVE, S_WELCOME, S_REJECT: bytes and the header only
    }
}
#undef FCF_AT
#ifdef __EMSCRIPTEN__
inline void sendTo(int s, const sockaddr_in& to, const void* data, int len) { fcfWsSend(s, (int)to.sin_addr.s_addr, ntohs(to.sin_port), data, len); }
inline int recvFrom(int s, void* buf, int cap, sockaddr_in& from) {
    int h = 0, p = 0, n = fcfWsRecv(s, buf, cap, &h, &p); if (n < 0) return -1;
    memset(&from, 0, sizeof from); from.sin_family = AF_INET; from.sin_addr.s_addr = (uint32_t)h; from.sin_port = htons((uint16_t)p); return n;
}
#else
inline void sendTo(int s, const sockaddr_in& to, const void* data, int len) {
#ifdef FCF_GFX_XSDK
    uint8_t type = len > (int)offsetof(Header, type) ? ((const uint8_t*)data)[offsetof(Header, type)] : 0;
#endif
    int sent;
    if (BIG_ENDIAN_HOST) {
        uint8_t wire[2048]; if (len < 0 || len > (int)sizeof wire) {
#ifdef FCF_GFX_XSDK
            xsdk_log_write("net: send type=%u len=%d result=-1 errno=%d", (unsigned)type, len, EMSGSIZE);
#endif
            return;
        }
        memcpy(wire, data, (size_t)len); turnPacket(wire, len);
        sent = (int)sendto(s, (const char*)wire, len, 0, (const sockaddr*)&to, sizeof to);
    } else sent = (int)sendto(s, (const char*)data, len, 0, (const sockaddr*)&to, sizeof to);
#ifdef FCF_GFX_XSDK
    xsdk_log_write("net: send type=%u len=%d result=%d errno=%d", (unsigned)type, len, sent, sent < 0 ? errno : 0);
#else
    (void)sent;
#endif
}
inline int recvFrom(int s, void* buf, int cap, sockaddr_in& from) {
    socklen_t fl = sizeof from; int n = (int)recvfrom(s, (char*)buf, cap, 0, (sockaddr*)&from, &fl);
#ifdef FCF_GFX_XSDK
    if (n > 0) {
        uint8_t type = n > (int)offsetof(Header, type) ? ((uint8_t*)buf)[offsetof(Header, type)] : 0;
        xsdk_log_write("net: recv type=%u len=%d", (unsigned)type, n);
    } else if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) xsdk_log_write("net: recvfrom error errno=%d", errno);
#endif
    if (BIG_ENDIAN_HOST && n > 0) turnPacket((uint8_t*)buf, n);
    return n;
}
#endif
inline bool sameAddr(const sockaddr_in& a, const sockaddr_in& b) { return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port; }
}
