// lan.h - 6.3 LAN GAME: host a game on this machine, or join one found on the same network (the user: "I want a LAN lobby with
// host and join option"). Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
//
// HOST runs the dedicated server's own code (src/server.cpp and brserver.cpp, in here as net::server) on a thread of its own,
// and this game joins it as any other does: the host is a player like the rest, and a game with a slow track to build does not
// hold the server up. JOIN asks the whole network the server list's question (C_QUERY) on LAN_PORTS ports, once a second or so;
// every server there answers for itself, one started by hand too. When the host leaves, the game is over for everyone.
// Not in the browser (no UDP) nor on the 360.
#pragma once
namespace lan {
static int mode = 0, race = 0, isle = 0, lapsN = 3; static bool bots = true;   // (page, row, hostRow: state.h) isle: 0 voted for in the lobby
static int cliHost = -1; static bool cliJoin = false; static char error[64] = "";   // (--lanhost, --lanjoin: tests)
static const char* MODES[4] = { "RACE", "FREE ROAM", "BATTLE ROYALE", "DOMINATION" };
#ifdef FCF_LAN
static const int LAN_PORT = net::DEFPORT, LAN_PORTS = 8; static const float ASK = 1.2f, GONE = 5.0f;   // (the ports a game may be on; s between questions; s unheard of before it is off the list)
struct Found { sockaddr_in addr; net::Info info; uint16_t proto; float age, ping; };
static std::vector<Found> found; static int sock = -1, asked = 0; static uint32_t nonce = 0; static double askT = -99;
// ---- the server's thread
static plat::Atomic state_;   // 0 none, 1 starting, 2 open, 3 its port would not open
static bool hosting = false, joinedIt = false; static int port = 0; static std::vector<std::string> args; static bool isBr = false;
static void serverUp(int ok) { plat::atomicSet(state_, ok ? 2 : 3); }
static int serverMain(void*) { std::vector<char*> v; for (std::string& s : args) v.push_back(&s[0]); if (net::server::runInGame((int)v.size(), v.data(), serverUp) != 0) plat::atomicSet(state_, 3); else plat::atomicSet(state_, 0); return 0; }
// ---- this machine's addresses on its networks, and each one's broadcast address (host byte order)
struct Nic { uint32_t ip, all; };
static std::vector<Nic> nics() {
    std::vector<Nic> r; auto put = [&](uint32_t ip, uint32_t all) { if (!ip || ip >> 24 == 127 || ip >> 16 == 0xA9FE) return; for (const Nic& n : r) if (n.ip == ip) return; r.push_back({ ip, all }); };   // (not the loopback, nor 169.254: no network gave it one)
    net::init();
#ifdef _WIN32
    char h[128] = ""; gethostname(h, sizeof h - 1); addrinfo q, *a = nullptr; memset(&q, 0, sizeof q); q.ai_family = AF_INET; q.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(h, nullptr, &q, &a) == 0) { for (addrinfo* i = a; i; i = i->ai_next) { sockaddr_in s; memcpy(&s, i->ai_addr, sizeof s); const uint32_t ip = ntohl(s.sin_addr.s_addr); put(ip, ip | 255); } freeaddrinfo(a); }   // (a home network's mask, 255.255.255.0: Windows also gets the all-ones address below)
#else
    const int s = (int)socket(AF_INET, SOCK_DGRAM, 0); if (s < 0) return r; static ifreq buf[32]; ifconf c; memset(&c, 0, sizeof c); c.ifc_len = sizeof buf; c.ifc_req = buf;
    if (ioctl(s, SIOCGIFCONF, &c) == 0) for (int i = 0; i < c.ifc_len / (int)sizeof(ifreq); i++) { ifreq q = buf[i]; sockaddr_in a; memcpy(&a, &q.ifr_addr, sizeof a); if (a.sin_family != AF_INET) continue; const uint32_t ip = ntohl(a.sin_addr.s_addr); uint32_t all = ip | 255;
        if (ioctl(s, SIOCGIFFLAGS, &q) == 0 && !(q.ifr_flags & IFF_UP)) continue; q = buf[i]; if (ioctl(s, SIOCGIFBRDADDR, &q) == 0) { memcpy(&a, &q.ifr_broadaddr, sizeof a); if (a.sin_addr.s_addr) all = ntohl(a.sin_addr.s_addr); } put(ip, all); }
    close(s);
#endif
    auto home = [](uint32_t ip) { return ip >> 16 == 0xC0A8 ? 0 : ip >> 24 == 10 ? 1 : ip >> 20 == 0xAC1 ? 2 : 3; }; std::stable_sort(r.begin(), r.end(), [&](const Nic& a, const Nic& b) { return home(a.ip) < home(b.ip); });   // (192.168 first: a house's; 172.16 is as often a virtual machine's)
    return r;
}
static const char* myAddress() { static char b[40] = ""; static double at = -99; if (plat::nowSec() - at > 5) { at = plat::nowSec(); const std::vector<Nic> n = nics(); if (n.empty()) b[0] = 0; else snprintf(b, sizeof b, "%u.%u.%u.%u:%d", n[0].ip >> 24, n[0].ip >> 16 & 255, n[0].ip >> 8 & 255, n[0].ip & 255, port); } return b; }
// a phone's Wi-Fi drops what is sent to everyone unless a game asks for it: held while a phone hosts
static void hearAll(bool on) {
#ifdef __ANDROID__
    static jobject lock = nullptr; JNIEnv* e = (JNIEnv*)SDL_AndroidGetJNIEnv(); if (!e || e->PushLocalFrame(16) != 0) return;
    if (!lock && on) { jobject act = (jobject)SDL_AndroidGetActivity(); jclass ac = act ? e->GetObjectClass(act) : nullptr; jmethodID gc = ac ? e->GetMethodID(ac, "getApplicationContext", "()Landroid/content/Context;") : nullptr; jobject ctx = gc ? e->CallObjectMethod(act, gc) : nullptr;
        jclass cc = ctx && !e->ExceptionCheck() ? e->GetObjectClass(ctx) : nullptr; jmethodID gs = cc ? e->GetMethodID(cc, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;") : nullptr; jobject wifi = gs ? e->CallObjectMethod(ctx, gs, e->NewStringUTF("wifi")) : nullptr;
        jclass wc = wifi && !e->ExceptionCheck() ? e->GetObjectClass(wifi) : nullptr; jmethodID mk = wc ? e->GetMethodID(wc, "createMulticastLock", "(Ljava/lang/String;)Landroid/net/wifi/WifiManager$MulticastLock;") : nullptr; jobject l = mk ? e->CallObjectMethod(wifi, mk, e->NewStringUTF("fogcityfury")) : nullptr;
        if (l && !e->ExceptionCheck()) { lock = e->NewGlobalRef(l); jmethodID rc = e->GetMethodID(e->GetObjectClass(lock), "setReferenceCounted", "(Z)V"); if (rc) e->CallVoidMethod(lock, rc, (jboolean)JNI_FALSE); } }
    if (lock && !e->ExceptionCheck()) { jmethodID m = e->GetMethodID(e->GetObjectClass(lock), on ? "acquire" : "release", "()V"); if (m) e->CallVoidMethod(lock, m); }
    if (e->ExceptionCheck()) e->ExceptionClear(); e->PopLocalFrame(nullptr);   // (no lock: those who type the address still get in)
#else
    (void)on;
#endif
}
static void stop() {
    if (!hosting) return; net::server::stopInGame(); for (int i = 0; i < 100 && plat::atomicGet(state_) != 0 && plat::atomicGet(state_) != 3; i++) net::sleepMs(5);   // (it looks every few milliseconds)
    hosting = joinedIt = false; hearAll(false); }
static bool portFree(int p) {   // (asked without SO_REUSEADDR: with it two servers could share one port on Linux)
    net::init(); const int s = (int)socket(AF_INET, SOCK_DGRAM, 0); if (s < 0) return false; sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_ANY); a.sin_port = htons((uint16_t)p); const bool ok = bind(s, (sockaddr*)&a, sizeof a) == 0; net::closeSock(s); return ok; }
static void closePage() { if (sock >= 0) net::closeSock(sock); sock = -1; found.clear(); page = 0; }
static void enter(const char* where, bool brSide) {   // join: a race's or free roam's side, or the battle royale's
    if (!nc.name[0]) snprintf(nc.name, sizeof nc.name, "PLAYER"); saveCfg(); nc.error[0] = 0; brn::error[0] = 0; snprintf(nc.host, sizeof nc.host, "%s", where); state = NETJOIN; if (brSide) brn::connect(where); else netConnect(); }
static bool host() {
    stop(); error[0] = 0; if (plat::atomicGet(state_) == 1 || plat::atomicGet(state_) == 2) { snprintf(error, sizeof error, "THE LAST GAME IS STILL CLOSING: TRY AGAIN"); return false; }
    port = 0; for (int k = 0; k < LAN_PORTS && !port; k++) if (portFree(LAN_PORT + k)) port = LAN_PORT + k; if (!port) { snprintf(error, sizeof error, "NO PORT FREE FROM %d TO %d", LAN_PORT, LAN_PORT + LAN_PORTS - 1); return false; }
    isBr = mode >= 2; char who[24]; snprintf(who, sizeof who, "%.16s'S GAME", nc.name[0] ? nc.name : "PLAYER"); args = { "fogcityfury", "--port", std::to_string(port), "--name", who, "--quiet" }; auto add = [&](std::initializer_list<const char*> l) { for (const char* c : l) args.push_back(c); };
    if (isBr) { static const char* IS[5] = { "0", "0", "1", "5", "4" }; add({ mode == 3 ? "--domination" : "--royale", "--whenready" }); if (isle) add({ "--track", IS[isle] }); if (!bots) add({ "--nobots", "--min", "2" }); }
    else { args.push_back("--track"); args.push_back(std::to_string(race)); args.push_back("--laps"); args.push_back(std::to_string(lapsN)); args.push_back("--bots"); args.push_back(bots ? "4" : "0"); if (mode == 1) add({ "--roam" }); }
    static bool once = false; if (!once) { once = true; atexit([] { stop(); }); }   // (closed before the server's own lists are gone)
    hosting = true; joinedIt = false; net::server::readyInGame(); plat::atomicSet(state_, 1); hearAll(true); plat::runDetached(serverMain, nullptr, "lan server"); return true;
}
static void open() { closePage(); srvClose(); srvMode = 0; error[0] = 0; nc.error[0] = 0; brn::error[0] = 0; nc.skipMenus = false; nc.autoReady = false; row = 0; page = 1; state = NETJOIN; askT = -99; }
static void ask() {
    if (sock < 0) { sock = net::openUdp(0); if (sock < 0) return; int one = 1; setsockopt(sock, SOL_SOCKET, SO_BROADCAST, (const char*)&one, sizeof one); }
    askT = plat::nowSec(); asked++; nonce = (uint32_t)plat::ticks() * 2654435761u + (uint32_t)asked; net::Query q; memset(&q, 0, sizeof q); q.h = net::header(net::C_QUERY, 0xFF); q.nonce = nonce; std::vector<uint32_t> to; for (const Nic& n : nics()) to.push_back(n.all); to.push_back(to.empty() ? 0x7F000001u : 0xFFFFFFFFu);   // (no network: this machine alone)
    for (uint32_t ip : to) for (int k = 0; k < LAN_PORTS; k++) { sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(ip); a.sin_port = htons((uint16_t)(LAN_PORT + k)); net::sendTo(sock, a, &q, sizeof q); }
}
static void listen() {
    if (sock < 0) return; uint8_t buf[256]; sockaddr_in from; for (int guard = 0; guard < 64; guard++) { const int n = net::recvFrom(sock, buf, sizeof buf, from); if (n <= 0) break; if (!net::valid(buf, n, sizeof(net::Info))) continue; net::Info in; memcpy(&in, buf, sizeof in); if (in.h.type != net::S_INFO || in.nonce != nonce) continue;
        in.name[sizeof in.name - 1] = 0; Found* f = nullptr; for (Found& x : found) if (net::sameAddr(x.addr, from)) f = &x; if (!f) { if (found.size() >= 8) continue; found.push_back(Found()); f = &found.back(); f->addr = from; } f->info = in; f->proto = in.h.proto; if (f->age > 0.1f || !f->ping) f->ping = (float)((plat::nowSec() - askT) * 1000); f->age = 0; }   // (asked twice over, all ones and its own network: the first answer times it)
}
static std::string where(const Found& f) { const uint32_t ip = ntohl(f.addr.sin_addr.s_addr); char b[40]; snprintf(b, sizeof b, "%u.%u.%u.%u:%d", ip >> 24, ip >> 16 & 255, ip >> 8 & 255, ip & 255, ntohs(f.addr.sin_port)); return b; }
static void joinIt(int k) { const Found f = found[k]; if (f.proto != net::PROTO) { snprintf(error, sizeof error, "THAT GAME IS ANOTHER VERSION: EVERYONE NEEDS THE SAME ONE"); return; } if (f.info.count >= f.info.maxp) { snprintf(error, sizeof error, "THAT GAME IS FULL"); return; } error[0] = 0; enter(where(f).c_str(), f.info.laps >= 100); }
static void frame(float dt) {   // every step of the game
    if (cliHost >= 0) { mode = cliHost % 4; cliHost = -1; host(); nc.skipMenus = true; state = NETJOIN; } if (cliJoin && page == 0 && !nc.on && !brn::on && state != NETLOBBY && state != RACE) { const bool r = nc.autoReady; open(); nc.skipMenus = true; nc.autoReady = r; }
    if (hosting) { const int s = plat::atomicGet(state_); const bool in = nc.on || brn::on;
        if (s == 3) { hosting = false; hearAll(false); snprintf(error, sizeof error, "COULD NOT OPEN THE GAME ON PORT %d", port); }
        else if (s == 2 && !joinedIt) { joinedIt = true; closePage(); char a[32]; snprintf(a, sizeof a, "127.0.0.1:%d", port); enter(a, isBr); if (!nc.on && !brn::on) { stop(); snprintf(error, sizeof error, "COULD NOT JOIN YOUR OWN GAME"); } }
        else if (joinedIt && !in) stop(); }   // (you left it, or it lost you: it goes with you)
    if (state != NETJOIN) { if (page) closePage(); return; } if (page != 1 || nc.on || brn::on) return;
    listen(); if (plat::nowSec() - askT > ASK) ask(); const int sel = row; for (size_t k = 0; k < found.size();) { found[k].age += dt; if (found[k].age > GONE) { found.erase(found.begin() + k); if (sel > (int)k + 1) row--; } else k++; } row = std::min(row, (int)found.size());
    if (cliJoin && !found.empty()) { cliJoin = false; joinIt(0); }
}
static int rows() { return 5; }
static bool shown(int r) { return r != 2 || mode == 0; }   // (laps: a race's alone)
static bool shownBots(int r) { return r != 3 || mode != 1; }
static void turn(int d) {
    if (hostRow == 0) mode = (mode + d + 4) % 4; if (hostRow == 1) { if (mode >= 2) isle = (isle + d + 5) % 5; else race = (race + d + net::TRACKS) % net::TRACKS; } if (hostRow == 2) lapsN = std::max(1, std::min(10, lapsN + d)); if (hostRow == 3) bots = !bots; }
static bool key(SDL_Keycode k) {   // true: the LAN pages had it
    if (state != NETJOIN || !page || srvMode != 0) return false; if (nc.on || brn::on) return false; if (hosting) return true;   // (opening: a moment)
    if (k == SDLK_n || k == SDLK_r) { if (k == SDLK_r) { askT = -99; tone(700, 0.08f, 0.3f, 2); return true; } srvMode = 2; srvSkipText = true; oskX = oskY = 0; plat::textInput(true); tone(700, 0.08f, 0.3f, 2); return true; }
    auto blip = [] { tone(700, 0.08f, 0.3f, 2); };
    if (page == 1) { const int n = (int)found.size() + 1; if (k == SDLK_ESCAPE) { closePage(); state = TITLE; blip(); } else if (k == SDLK_UP) { row = (row + n - 1) % n; blip(); } else if (k == SDLK_DOWN) { row = (row + 1) % n; blip(); }
        else if (k == SDLK_RETURN || k == SDLK_SPACE) { blip(); if (row == 0) { page = 2; hostRow = 0; error[0] = 0; } else joinIt(row - 1); } return true; }
    if (k == SDLK_ESCAPE) { page = 1; blip(); } else if (k == SDLK_UP || k == SDLK_DOWN) { do hostRow = (hostRow + (k == SDLK_UP ? rows() - 1 : 1)) % rows(); while (!shown(hostRow) || !shownBots(hostRow)); blip(); } else if ((k == SDLK_LEFT || k == SDLK_RIGHT) && hostRow < 4) { turn(k == SDLK_LEFT ? -1 : 1); blip(); }
    else if (k == SDLK_RETURN || k == SDLK_SPACE) { blip(); if (hostRow == 4 || touchOn) host(); else turn(1); } return true;
}
static const float X0 = 560, Y0 = 150, RH = 46;   // (half the panel's width; the first row; a row's height)
static bool tap(float x, float y) {   // a finger or the mouse on a row: once picks it, again goes
    if (state != NETJOIN || !page || srvMode != 0 || nc.on || brn::on || fabsf(x - uiW / 2) > X0 + 20) return false; const int r = (int)floorf((y - Y0) / RH); if (r < 0) return false;
    if (page == 1) { if (r > (int)found.size()) return false; if (r == row || r == 0) { row = r; key(SDLK_RETURN); } else { row = r; tone(700, 0.08f, 0.3f, 2); } return true; }
    if (r >= rows() || !shown(r) || !shownBots(r)) return false; hostRow = r; key(r == 4 ? SDLK_RETURN : x < uiW / 2 + 60 ? SDLK_LEFT : SDLK_RIGHT); return true;
}
static void draw() {
    const float Wd = ui.W; char b[96]; const V3 white(1, 1, 1), yel(1, 0.85f, 0.2f), dim(0.55f, 0.58f, 0.65f), hi(0.10f, 0.32f, 0.55f), good(0.4f, 1, 0.6f), bad(1, 0.4f, 0.3f), soft(0.75f, 0.8f, 0.9f); const float x0 = Wd / 2 - X0;
    auto P = [](const char* k, const char* p) { return padUI && !touchOn ? p : k; };
    ui.text(Wd / 2, 30, 6, yel, page == 2 ? "HOST A LAN GAME" : "LAN GAME", 1, 1, 0.12f); if (srvMode != 0) return;   // (hud.h draws the name being typed)
    ui.rect(x0 - 20, 110, 2 * X0 + 40, 440, V3(0.03f, 0.04f, 0.07f), 0.78f);
    auto line = [&](int r, bool on) { const float y = Y0 + r * RH; ui.rect(x0 - 10, y, 2 * X0 + 20, RH - 6, on ? hi : V3(0.06f, 0.07f, 0.10f), on ? 0.95f : 0.5f); return y + 12; };
    if (page == 1) {
        float y = line(0, row == 0); ui.text(x0, y, 2.8f, row == 0 ? yel : white, "+  HOST A GAME"); ui.text(x0 + 2 * X0, y + 3, 2.0f, soft, "ON THIS MACHINE, FOR EVERYONE ON YOUR NETWORK", 2); ui.text(x0, 124, 2, dim, "GAMES ON YOUR NETWORK");
        static const char* PH[6] = { "LOBBY", "STARTING", "RACING", "RESULTS", "SHOWDOWN", "ROAM" }; static const char* BP[3] = { "LOBBY", "IN A MATCH", "RESULTS" };
        for (int k = 0; k < (int)found.size(); k++) { const Found& f = found[k]; const bool on = row == k + 1, brS = f.info.laps >= 100; y = line(k + 1, on); ui.text(x0, y, 2.6f, on ? yel : white, f.info.name);
            if (f.proto != net::PROTO) { ui.text(x0 + 480, y, 2.2f, bad, f.proto < net::PROTO ? "AN OLDER VERSION OF THE GAME" : "A NEWER VERSION OF THE GAME"); continue; }
            ui.text(x0 + 420, y, 2.2f, soft, brS ? (f.info.laps == 101 ? "DOMINATION" : "BATTLE ROYALE") : f.info.phase == net::ROAM ? "FREE ROAM" : "RACE"); if (!brS || f.info.phase) ui.text(x0 + 660, y, 2.2f, white, f.info.track < NTRACKS ? TRACKS[f.info.track].name : "CUSTOM TRACK");
            snprintf(b, sizeof b, "%s   %d/%d", brS ? BP[f.info.phase < 3 ? f.info.phase : 0] : PH[f.info.phase < 6 ? f.info.phase : 0], f.info.count, f.info.maxp); ui.text(x0 + 2 * X0, y, 2.2f, f.info.count >= f.info.maxp ? bad : good, b, 2); }
        if (found.empty()) { char d[4] = ""; for (int k = 0; k < (int)(T * 2) % 4; k++) strcat(d, "."); snprintf(b, sizeof b, "LOOKING FOR GAMES%s", d); ui.text(Wd / 2, 280, 3, soft, b, 1); ui.text(Wd / 2, 330, 2.1f, dim, "ONE PLAYER HOSTS. IT SHOWS UP HERE FOR EVERYONE ON THE SAME WI-FI OR CABLE.", 1); ui.text(Wd / 2, 358, 2.1f, dim, "NOT SHOWING? THE HOST'S SCREEN HAS ITS ADDRESS: ADD IT UNDER ONLINE.", 1); }
    } else {
        ui.text(x0, 124, 2, dim, "WHAT WILL YOU PLAY?"); static const char* NM[5] = { "MODE", "ISLAND", "LAPS", "COMPUTER PLAYERS", "" }; static const char* IS[5] = { "VOTED FOR IN THE LOBBY", TRACKS[0].name, TRACKS[1].name, TRACKS[5].name, TRACKS[4].name };
        for (int r = 0; r < 4; r++) { const bool on = hostRow == r, off = !shown(r) || !shownBots(r); const float y = line(r, on); ui.text(x0, y, 2.6f, off ? V3(0.3f, 0.32f, 0.36f) : on ? white : soft, NM[r]); if (off) continue;
            if (r == 0) snprintf(b, sizeof b, "<   %s   >", MODES[mode]); if (r == 1) snprintf(b, sizeof b, "<   %s   >", mode >= 2 ? IS[isle] : TRACKS[race].name); if (r == 2) snprintf(b, sizeof b, "<   %d   >", lapsN); if (r == 3) snprintf(b, sizeof b, "<   %s   >", bots ? "ON" : "OFF"); ui.text(Wd / 2 + 260, y, 2.6f, on ? yel : white, b, 1); }
        const float y = line(4, hostRow == 4); ui.text(Wd / 2, y, 2.8f, hostRow == 4 ? yel : white, hosting ? "OPENING..." : "OPEN THE LOBBY", 1);
        ui.text(Wd / 2, 420, 2.1f, dim, mode == 0 ? "UP TO 10 PLAYERS. THE RACE STARTS WHEN EVERYONE IS READY." : mode == 1 ? "UP TO 10 PLAYERS ON THE ISLAND TOGETHER, NO RACE." : mode == 2 ? "UP TO 25 PLAYERS. THE DROP IS WHEN EVERYONE IS READY." : "UP TO 25 PLAYERS, TWO TEAMS, THREE FLAGS.", 1); ui.text(Wd / 2, 448, 2.1f, dim, "THE GAME LASTS AS LONG AS YOU ARE IN IT. A FIREWALL MAY ASK: ALLOW IT.", 1);
    }
    snprintf(b, sizeof b, "YOUR NAME:  %s", nc.name); ui.text(Wd / 2, 562, 2.6f, white, b, 1);
    const char* er = error[0] ? error : nc.error[0] ? nc.error : brn::error; if (nc.on || brn::on) ui.text(Wd / 2, 600, 3, good, P("JOINING...   ESC: CANCEL", "JOINING...   {B} CANCEL"), 1); else if (er[0]) ui.text(Wd / 2, 600, 2.6f, bad, er, 1);
    if (!touchOn) ui.text(Wd / 2, 652, 2.2f, white, page == 1 ? P("UP / DOWN: PICK     ENTER: GO     N: YOUR NAME     ESC: BACK", "{DPAD} PICK     {A} GO     {B} BACK") : P("UP / DOWN: PICK     LEFT / RIGHT: CHANGE     ENTER: GO     ESC: BACK", "{DPAD} PICK AND CHANGE     {A} GO     {B} BACK"), 1);
}
static void banner(float y) {   // in the lobby: that it is yours, and how the others get in
    if (!hosting) return; char b[128]; const char* a = myAddress(); if (a[0]) snprintf(b, sizeof b, "YOU ARE THE HOST. THE OTHERS: LAN GAME, OR ADD  %s  UNDER ONLINE", a); else snprintf(b, sizeof b, "YOU ARE THE HOST, BUT THIS MACHINE IS ON NO NETWORK"); ui.rect(ui.W / 2 - 440, y - 6, 880, 26, V3(0.03f, 0.04f, 0.07f), 0.75f); ui.text(ui.W / 2, y, 2.1f, a[0] ? V3(0.5f, 1, 0.6f) : V3(1, 0.4f, 0.3f), b, 1); }
static void json(FILE* o) { fprintf(o, "\"lan\":[%d,%d,%d,%d,%d,%d],", page, hosting ? 1 : 0, port, (int)found.size(), asked, (int)nics().size()); fprintf(o, "\"lanBr\":[%u,%d,%d],", brn::inSeed, brn::maxPeople, brn::inMatch() ? 1 : 0); }   // (lanBr: a battle royale's seed, most people there, in the match) the page; hosting; its port; games found; questions asked; networks this machine is on
#else
static void open() {} static void frame(float) {} static bool key(SDL_Keycode) { return false; } static bool tap(float, float) { return false; } static void draw() {} static void banner(float) {} static void json(FILE*) {} static void closePage() {}
#endif
}   // namespace lan
