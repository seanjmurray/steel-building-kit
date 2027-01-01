// Why does a player see no bolts and cannot bolt or cut? All of that goes through the link between the games (net.h). Where a player
// has no link, or another version of the kit, both of them are told on screen and it is in the log, once for each player
#pragma once
static std::string verText(int v) { if (!v) return "an older kit"; char b[32]; snprintf(b, sizeof b, "kit %d.%d.%d", v / 10000, v / 100 % 100, v % 100); return b; }
// 0 no link, 1 linked, 2 linked, but another version of the kit
static int linkOf(const Link& L, Id id) { auto g = L.guests.find(id); return g == L.guests.end() || !g->second.on ? 0 : g->second.ver == KITVER ? 1 : 2; }
struct LinkSays {
    static const DWORD WAIT = 45000;                           // whoever comes in loads the site first
    struct One { DWORD since; bool lone, other; }; std::map<Id, One> them; One host = { 0, false, false };
    std::vector<std::pair<std::string, std::string>> out;      // what to show, and what to write
    void Host(Link& L, DWORD now) {
        host = { 0, false, false }; const std::vector<Peer> P = L.net.Players();
        for (auto it = them.begin(); it != them.end();) { bool here = false; for (auto& p : P) here |= p.id == it->first; if (here) ++it; else it = them.erase(it); }
        for (auto& p : P) {
            auto f = them.find(p.id); if (f == them.end()) f = them.insert({ p.id, One{ now, false, false } }).first; One& o = f->second; const int s = linkOf(L, p.id); char no[24]; snprintf(no, sizeof no, "player %d", p.no);
            if (!s && !o.lone && now - o.since > WAIT) { o.lone = true; out.push_back({ L.net.NameOf(p) + " has no link to this kit: no bolts, no cutting. Both need the same mods", std::string(no) + " has no link: they have no kit, another game build, or its code did not start there" }); }
            if (s && o.lone) { o.lone = false; out.push_back({ L.net.NameOf(p) + " is linked now", "" }); }
            if (s == 2 && !o.other) { o.other = true; const int v = L.guests[p.id].ver; out.push_back({ L.net.NameOf(p) + " has " + verText(v) + ", you have " + verText(KITVER) + ". Both need the same", std::string(no) + " has " + verText(v) + ", this is " + verText(KITVER) + ": both need the same version" }); }
        }
    }
    void Guest(const Link& L, bool linked, DWORD now) {
        them.clear(); if (!host.since) host.since = now ? now : 1;
        if (!linked && !host.lone && now - host.since > WAIT) { host.lone = true; out.push_back({ "No link to the host's kit: no bolts, no cutting. Both need the same mods", "no link to the host: no kit there, another game build, or its code did not start there" }); }
        if (linked && host.lone) { host.lone = false; out.push_back({ "Linked to the host now", "" }); }
        if (linked && L.ver != KITVER && !host.other) { host.other = true; out.push_back({ "The host has " + verText(L.ver) + ", you have " + verText(KITVER) + ". Both need the same", "the host has " + verText(L.ver) + ", this is " + verText(KITVER) + ": both need the same version" }); }
    }
};
