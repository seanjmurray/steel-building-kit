// Messages between the players' games, over Steam's own public networking calls (ISteamNetworkingMessages, flat API of the steam_api64.dll
// the game already runs with). The host's game tells the guests its state, a guest's game asks the host to do something.
// Who the players are: the game's network turn has a list of them; only their number and their Steam id are read, nothing is changed.
#pragma once
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <string>
#include <vector>
#include "modloader.h"
#include "version.h"
typedef unsigned long long Id;
struct Peer { int no; Id id; };
struct Net {
    static const uint32_t TURN = 0xC177B0;                     // the game's network turn (net, ...), and the two places that call it
    const MLApi* ml; const char* mod; int channel; bool ready;
    // ---- Steam
    typedef void* (*Get)(); typedef int (*Send)(void*, const void*, const void*, uint32_t, int, int); typedef int (*Recv)(void*, int, void**, int); typedef bool (*Accept)(void*, const void*);
    typedef void (*Clear)(void*); typedef void (*SetId)(void*, Id); typedef Id (*GetId)(void*); typedef void (*Release)(void*); typedef const char* (*Name)(void*, Id);
    Get get, friends; Send send_; Recv recv_; Accept accept_; Clear clear_; SetId setId; GetId getId; Release release_; Name name_;
    static Net*& self() { static Net* s; return s; }
    std::vector<Peer> peers; SRWLOCK lock; DWORD seen;         // the players as the last network turn had them
    static bool copy(uintptr_t from, void* to, size_t n) { SIZE_T got = 0; return from > 0x10000 && ReadProcessMemory(GetCurrentProcess(), (const void*)from, to, n, &got) && got == n; }
    static Id number(uintptr_t text, uint64_t len) { char t[18] = ""; if (len != 17 || !copy(text, t, 17)) return 0; Id v = 0; for (int k = 0; k < 17; k++) { if (t[k] < '0' || t[k] > '9') return 0; v = v * 10 + (t[k] - '0'); } return v / 100000000000000ull == 765 ? v : 0; }
    void look(uintptr_t net) {
        int me = 0; if (!ml->Session || !ml->Session(&me)) { AcquireSRWLockExclusive(&lock); peers.clear(); ReleaseSRWLockExclusive(&lock); return; }
        std::vector<Peer> p; uint64_t list[2] = { 0, 0 };
        if (copy(net + 0x1460, list, sizeof list) && list[0] && list[1] <= 64) for (uint64_t k = 0; k < list[1]; k++) {
            uint64_t one = 0, text[2]; int32_t no = -1; if (!copy(list[0] + k * 8, &one, 8) || !one || !copy(one + 8, &no, 4) || no < 0 || no > 63 || no == me || !copy(one + 0x18, text, sizeof text)) continue;
            if (Id id = number(text[0], text[1])) p.push_back({ no, id });
        }
        bool host = false; for (auto& q : p) host |= q.no == 0;
        if (me && !host) { uint64_t text[2]; if (copy(net + 0x12B0, text, sizeof text)) if (Id id = number(text[0], text[1])) p.push_back({ 0, id }); }
        AcquireSRWLockExclusive(&lock); peers.swap(p); seen = GetTickCount(); ReleaseSRWLockExclusive(&lock);
    }
    typedef uintptr_t (*TurnFn)(uintptr_t, uintptr_t);
    static TurnFn& was(int k) { static TurnFn f[2]; return f[k]; }
    template <int K> static uintptr_t turn(uintptr_t net, uintptr_t b) { if (self()) self()->look(net); return was(K)(net, b); }
    bool Start(const MLApi* api, const char* m, int ch) {
        ml = api; mod = m; channel = ch; ready = false; seen = 0; lock = SRWLOCK_INIT;
        if (ml->version < 5 || !ml->HookCall || strcmp(ml->game_id, "8bc760ee0dcf")) { ml->Log(mod, "between players: this game build is not known, guests use the wrench"); return false; }
        HMODULE h = GetModuleHandleW(L"steam_api64.dll"); auto f = [&](const char* n) { return h ? (void*)GetProcAddress(h, n) : (void*)0; };
        get = (Get)f("SteamAPI_SteamNetworkingMessages_SteamAPI_v002"); send_ = (Send)f("SteamAPI_ISteamNetworkingMessages_SendMessageToUser"); recv_ = (Recv)f("SteamAPI_ISteamNetworkingMessages_ReceiveMessagesOnChannel"); accept_ = (Accept)f("SteamAPI_ISteamNetworkingMessages_AcceptSessionWithUser");
        clear_ = (Clear)f("SteamAPI_SteamNetworkingIdentity_Clear"); setId = (SetId)f("SteamAPI_SteamNetworkingIdentity_SetSteamID64"); getId = (GetId)f("SteamAPI_SteamNetworkingIdentity_GetSteamID64"); release_ = (Release)f("SteamAPI_SteamNetworkingMessage_t_Release");
        friends = (Get)f("SteamAPI_SteamFriends_v018"); if (!friends) friends = (Get)f("SteamAPI_SteamFriends_v017"); name_ = (Name)f("SteamAPI_ISteamFriends_GetFriendPersonaName");
        if (!get || !send_ || !recv_ || !accept_ || !clear_ || !setId || !getId || !release_) { ml->Log(mod, "between players: Steam's messages were not found, guests use the wrench"); return false; }
        self() = this;
        const int a = ml->HookCall(mod, 0x97CE1F, TURN, (void*)&turn<0>, (void**)&was(0)), b = ml->HookCall(mod, 0x94E654, TURN, (void*)&turn<1>, (void**)&was(1));
        ready = a || b; ml->Log(mod, ready ? "between players: ready" : "between players: the game's network turn was not found, guests use the wrench"); return ready;
    }
    std::vector<Peer> Players() { std::vector<Peer> p; AcquireSRWLockShared(&lock); if (seen && GetTickCount() - seen < 5000) p = peers; ReleaseSRWLockShared(&lock); return p; }
    struct Ident { uint64_t b[17]; };                          // SteamNetworkingIdentity, 136 bytes
    bool Say(Id to, const std::string& t) { void* m = ready ? get() : 0; if (!m || t.empty() || t.size() > 60000) return false; Ident i; clear_(&i); setId(&i, to); return send_(m, &i, t.data(), (uint32_t)t.size(), 8 | 32, channel) == 1; }      // reliable, a broken session starts again
    void Welcome(Id who) { void* m = ready ? get() : 0; if (!m) return; Ident i; clear_(&i); setId(&i, who); accept_(m, &i); }
    bool Hear(Id* from, std::string* t) {
        void* m = ready ? get() : 0; if (!m) return false; void* q = 0; if (recv_(m, channel, &q, 1) != 1 || !q) return false;
        struct Head { const char* data; int size; uint32_t conn; Ident who; }; Head* h = (Head*)q; *from = getId(&h->who); t->clear(); if (h->data && h->size > 0 && h->size <= 60000) t->assign(h->data, h->size); release_(q); return true;
    }
    std::string NameOf(const Peer& p) { void* f = ready && friends && name_ ? friends() : 0; const char* n = f ? name_(f, p.id) : 0; std::string o; if (n) for (const char* c = n; *c && o.size() < 24; c++) if ((unsigned char)*c >= 32) o += *c; while (!o.empty() && ((unsigned char)o.back() & 0xC0) == 0x80) o.pop_back(); if (!o.empty() && (unsigned char)o.back() >= 0xC0) o.pop_back(); if (o.empty() || o == "[unknown]") { char b[24]; snprintf(b, sizeof b, "Player %d", p.no + 1); o = b; } return o; }
};
// One table of texts, kept the same at every guest's as at the host's, and requests the other way
typedef std::map<std::string, std::string> Table;
struct Link {
    Net net; Table view;                                       // at a guest's: the host's table
    int ver = 0;                                               // at a guest's: the kit of the host, 0: one from before 1.2.43, which does not say
    bool linked; int may; DWORD heard, hello, told; Id hostId; unsigned sid; std::vector<std::pair<Peer, std::string>> asks; std::vector<std::string> notes;
    struct Guest { Table sent; DWORD last; int wrong; bool on; int ver; }; std::map<Id, Guest> guests;
    static unsigned hash(const Table& t) { unsigned h = 2166136261u; for (auto& e : t) { for (char c : e.first) h = (h ^ (unsigned char)c) * 16777619u; h = (h ^ 1) * 16777619u; for (char c : e.second) h = (h ^ (unsigned char)c) * 16777619u; h = (h ^ 2) * 16777619u; } return h; }
    void Reset() { view.clear(); linked = false; may = 0; heard = hello = told = 0; hostId = 0; ver = 0; asks.clear(); notes.clear(); guests.clear(); sid = GetTickCount() * 2654435761u | 1; }
    bool Start(const MLApi* api, const char* mod, int channel) { Reset(); return net.Start(api, mod, channel); }
    // the host's part: hear the requests, keep every guest's table up to date
    void Host(const Table& now, int (*allowed)(Id), unsigned every) {
        if (!net.ready) return; const DWORD t = GetTickCount(); const std::vector<Peer> P = net.Players(); if (P.empty()) { guests.clear(); return; }
        for (auto it = guests.begin(); it != guests.end();) { bool here = false; for (auto& p : P) here |= p.id == it->first; if (here) ++it; else it = guests.erase(it); }
        if (t - hello > 1000) { hello = t; for (auto& p : P) net.Welcome(p.id); }
        Id from; std::string m; for (int k = 0; k < 64 && net.Hear(&from, &m); k++) {
            const Peer* who = 0; for (auto& p : P) if (p.id == from) who = &p; if (!who || m.empty()) continue;      // only those in this session
            Guest& g = guests[from];
            if (m[0] == 'H') {
                int fresh = 0, v_ = 0; unsigned h = 0; if (sscanf(m.c_str(), "H1 %d %u v%d", &fresh, &h, &v_) < 2) continue; g.ver = v_; char b[64]; snprintf(b, sizeof b, "W%u %d v%d", sid, allowed(from), KITVER); net.Say(from, b);
                if (!g.on) net.ml->Log(net.mod, v_ ? "between players: player %d is linked, kit %d" : "between players: player %d is linked, kit from before 1.2.43", who->no, v_);
                g.wrong = !fresh && h != hash(g.sent) ? g.wrong + 1 : 0; if (fresh || g.wrong >= 2 || !g.on) { g.sent.clear(); g.wrong = 0; net.Say(from, "C"); } g.on = true; g.last = t;
            } else if (m[0] == 'A' && g.on && asks.size() < 64) asks.push_back({ *who, m.substr(1) });
        }
        if (t - told < every) return; told = t;
        for (auto& e : guests) if (e.second.on) {
            Table& s = e.second.sent; std::string o = "M"; auto flush = [&]() { if (o.size() > 1) net.Say(e.first, o); o = "M"; };
            for (auto it = s.begin(); it != s.end();) if (!now.count(it->first)) { o += "-" + it->first + "\n"; it = s.erase(it); if (o.size() > 40000) flush(); } else ++it;
            for (auto& r : now) { auto h = s.find(r.first); if (h != s.end() && h->second == r.second) continue; o += "+" + r.first + "\t" + r.second + "\n"; s[r.first] = r.second; if (o.size() > 40000) flush(); }
            flush();
        }
    }
    void Tell(Id who, const std::string& note) { net.Say(who, "T" + note); }
    // the guest's part. true when the host's table is here
    bool Guest_() {
        if (!net.ready) return false; const DWORD t = GetTickCount(); Id host = 0; for (auto& p : net.Players()) if (p.no == 0) host = p.id;
        if (!host) { if (linked || !view.empty()) Reset(); return false; } if (host != hostId) { Reset(); hostId = host; }
        Id from; std::string m; for (int k = 0; k < 64 && net.Hear(&from, &m); k++) {
            if (from != host || m.empty()) continue;
            if (m[0] == 'W') { unsigned s = 0; int a = 0, v_ = 0; const int got = sscanf(m.c_str(), "W%u %d v%d", &s, &a, &v_); if (got >= 2) { if (got == 3) ver = v_; if (!linked) net.ml->Log(net.mod, "between players: linked to the host"); linked = true; may = a; heard = t; } }
            else if (m[0] == 'C') view.clear();
            else if (m[0] == 'T') notes.push_back(m.substr(1, 100));
            else if (m[0] == 'M') { heard = t; size_t a = 1; while (a < m.size()) { size_t e = m.find('\n', a); if (e == std::string::npos) break; const std::string l = m.substr(a, e - a); a = e + 1; if (l.empty()) continue; if (l[0] == '-') view.erase(l.substr(1)); else { const size_t b = l.find('\t'); if (b != std::string::npos) view[l.substr(1, b - 1)] = l.substr(b + 1); } } if (view.size() > 20000) view.clear(); }
        }
        if (linked && t - heard > 12000) { linked = false; net.ml->Log(net.mod, "between players: the host does not answer"); }
        if (!hello || t - hello > (linked ? 2500u : 1000u)) { hello = t ? t : 1; net.Welcome(host); char b[64]; snprintf(b, sizeof b, "H1 %d %u v%d", linked ? 0 : 1, hash(view), KITVER); net.Say(host, b); }
        return linked;
    }
    bool Ask(const std::string& what) { return linked && net.Say(hostId, "A" + what); }
};
