// Where does the game keep the lifting points of a piece? Looked for once a session, a little each tick, and only read: the log gets the answer.
// With it, bolted pieces can later be left out of what the chains show. Two girders are compared: 0.85 m up and 5.5 m along is a pair nothing else has.
#pragma once
struct EyeSeek {
    uintptr_t site = 0, a = 0, b = 0; DWORD from = 0; int stage = 0, at = 0, hits = 0, looked = 0; std::vector<uint8_t> A, B, m; std::vector<std::pair<int, uintptr_t>> both; size_t two = 0; std::vector<uint8_t> in;
    static void grab(uintptr_t p, size_t n, std::vector<uint8_t>& o) { o.assign(n, 0); for (size_t k = 0; k < n;) { const size_t s = std::min(n - k, (size_t)0x1000 - ((p + k) & 0xFFF)); if (!rd(p + k, &o[k], s)) memset(&o[k], 0, s); k += s; } }
    static uintptr_t q(const std::vector<uint8_t>& v, size_t p) { uintptr_t x = 0; if (p + 8 <= v.size()) memcpy(&x, &v[p], 8); return x; }
    static bool ptr(uintptr_t p) { return p > 0x10000 && p < 0x7FFF00000000ull && !(p & 7); }
    // the places in v that hold (0.85, 5.5) or (0.85, -5.5): f first float one, d first double one, and how far to the next
    static bool find(const std::vector<uint8_t>& v, int* first, int* gap, bool* dbl) {
        int was = -1; for (size_t p = 0; p + 16 <= v.size(); p += 4) {
            float f[2]; memcpy(f, &v[p], 8); double d[2]; memcpy(d, &v[p], 16); const bool F = fabs(f[0] - 0.85f) < 1e-3 && fabs(fabs(f[1]) - 5.5f) < 1e-3, D = fabs(d[0] - 0.85) < 1e-3 && fabs(fabs(d[1]) - 5.5) < 1e-3; if (!F && !D) continue;
            if (was < 0) was = (int)p, *first = was, *dbl = D, *gap = 0; else { *gap = (int)p - was; return true; } }
        return was >= 0;
    }
    void Tick(uintptr_t st, const SBPlaced* all, int n, DWORD now) {
        if (st != site) { *this = EyeSeek(); site = st; from = now; } if (stage == 9 || now - from < 45000) return;
        int have = 0; uintptr_t g[2] = { 0, 0 }; bool sa = false, sb = false; for (int i = 0; i < n; i++) if (!strcmp(all[i].id, "stl_girder")) { if (have < 2) g[have++] = all[i].machine; sa |= all[i].machine == a; sb |= all[i].machine == b; }
        int F, G; bool D;
        if (stage == 0) { if (have < 2) return; a = g[0]; b = g[1]; grab(a, 0x6000, A); grab(b, 0x6000, B); stage = 1; at = 0; if (find(A, &F, &G, &D)) hits++, ml->Log(MOD, "lifting points: in the piece itself at +0x%X, %s, %d apart", F, D ? "doubles" : "floats", G); return; }
        if (!sa || !sb) { stage = 0; return; }             // one was taken away: start again
        for (int k = 0; k < 48 && stage == 1; k++, at += 8) {
            if (at + 8 > (int)A.size()) { stage = 2; at = 0; break; } const uintptr_t p = q(A, at), p2 = q(B, at); if (!ptr(p)) continue; if (p == p2 && both.size() < 80) { bool had = false; for (auto& x : both) had |= x.second == p; if (!had) both.push_back({ at, p }); }
            looked++; grab(p, 0x2000, m); if (!find(m, &F, &G, &D)) continue; std::vector<uint8_t> m2; int F2 = -1, G2 = 0; bool D2 = false; if (ptr(p2)) { grab(p2, 0x2000, m2); if (!find(m2, &F2, &G2, &D2)) F2 = -1; }
            const uintptr_t e = q(A, at + 8), c = q(A, at + 16); if (hits++ < 8) ml->Log(MOD, "lifting points: piece+0x%X -> +0x%X, %s, %d apart; the next two are %+lld and %+lld from it; second girder %s, %s", at, F, D ? "doubles" : "floats", G, (long long)(e - p), (long long)(c - p), F2 == F && G2 == G ? "the same way" : "not so", p == p2 ? "shared" : "its own");
        }
        for (int k = 0; k < 48 && stage == 2; k++) {
            if (two >= both.size()) { stage = 9; ml->Log(MOD, "lifting points: looked at %d places, %zu shared, %d found", looked, both.size(), hits); break; }
            if (!at) grab(both[two].second, 0x800, in); if (at + 8 > (int)in.size()) { at = 0; two++; continue; } const uintptr_t p = q(in, at); at += 8; if (!ptr(p)) continue; looked++; grab(p, 0x1000, m); if (!find(m, &F, &G, &D)) continue;
            if (hits++ < 8) ml->Log(MOD, "lifting points: piece+0x%X -> shared +0x%X -> +0x%X, %s, %d apart; the next two are %+lld and %+lld from it", both[two].first, at - 8, F, D ? "doubles" : "floats", G, (long long)(q(in, at) - p), (long long)(q(in, at + 8) - p));
        }
    }
};
// Bolted pieces without chain points. What a kind of piece is like is one record that all of its pieces share, and each piece holds a pointer to it (and,
// beside it, the counter that keeps it alive). A bolted piece gets a second record: the same in everything, but its list of chain points is empty. The first
// bolt out, or you come near, and it has the real one again. Nothing in the shared record changes, so new pieces and saves know nothing of this.
// Every step is checked first: the list must hold just the points we made, and the record nothing that points back into itself from outside.
#include "eye_points.h"
// what a crane is to take keeps its points, bolted or not: a section that is free (hoist.h), and one that still stands on its braces: a braced column and all that hangs on it by its bolts
struct EyeKeep {
    std::set<std::string> on; DWORD at = 0;
    bool has(const std::string& name) const { return inHoist.count(name) || on.count(name); }
    void Look(DWORD now) { if (at && now - at < 500) return; at = now ? now : 1; on.clear(); for (auto& k : nails) if ((k.second.slot == KEEP && k.second.host == k.first) || k.second.host.find("stl_asm_") != std::string::npos) on.insert(k.first); if (on.empty()) return;
        for (bool more = true; more;) { more = false; for (auto& k : nails) if (k.second.mask && !on.count(k.first) && on.count(k.second.host)) on.insert(k.first), more = true; } }
};
static EyeKeep eyeKeep;
struct EyeHide {
    static const size_t REC = 0x1D70, LIST = 0x280, SIZE = 0x8000, CORE = 0x1000, STEP = 0x90; struct Kind { uintptr_t real = 0; uint8_t* bare = 0; const char* why = 0; };
    std::map<std::string, Kind> kinds; std::map<std::string, uintptr_t> now_; uintptr_t site = 0, tried = 0; std::string triedName, triedId; DWORD triedAt = 0; int beat = 0, proven = 0; bool off = false; DWORD told = 0;
    static uintptr_t Q(uintptr_t p) { uintptr_t v = 0; return rd(p, &v, 8) ? v : 0; }
    static bool ptr(uintptr_t p) { return p > 0x10000 && p < 0x7FFF00000000ull && !(p & 7); }
    static const char* Copy(const char* id, uintptr_t real, uintptr_t counter, Kind& k) {      // NULL: done
        int e = -1; for (size_t i = 0; i < sizeof EYESOF / sizeof *EYESOF; i++) if (!strcmp(EYESOF[i].id, id)) { e = (int)i; break; } if (e < 0) return "no chain points";
        if (!ptr(real) || counter + 0x10 != real) return "another record"; int32_t c[2]; if (!rd(counter + 8, c, 8) || c[0] < 1 || c[0] > 1000000 || c[1] < 1 || c[1] > 1000000) return "another counter";
        uintptr_t l[3]; if (!rd(real + LIST, l, 24) || !ptr(l[0]) || l[1] != (uintptr_t)EYESOF[e].n || l[2] < l[1] || l[2] > 64) return "another list";
        for (int i = 0; i < EYESOF[e].n; i++) { float f[3]; if (!rd(l[0] + STEP * i + 0x10, f, 12)) return "another list"; for (int j = 0; j < 3; j++) if (!(fabs(f[j] - EYEPTS[EYESOF[e].from + i][j]) < 2e-3)) return "other points"; }
        std::vector<uint8_t> v; EyeSeek::grab(real, SIZE, v); { uint8_t t[8]; if (!rd(real + CORE - 8, t, 8)) return "too short"; }
        for (size_t p = 0; p + 8 <= CORE; p += 8) { const uintptr_t q = EyeSeek::q(v, p); if (q >= real && q < real + CORE) continue; if (!ptr(q)) continue; uintptr_t b[4]; if (!rd(q, b, 32)) continue; for (uintptr_t x : b) if (x >= real && x < real + CORE) return "a tree in it"; }
        uint8_t* m = new uint8_t[SIZE + 0x40]; m += 0x40 - ((uintptr_t)m & 0x3F); for (size_t p = 0; p + 8 <= CORE; p += 8) { const uintptr_t q = EyeSeek::q(v, p); if (q >= real && q < real + CORE) { const uintptr_t w = (uintptr_t)m + (q - real); memcpy(&v[p], &w, 8); } }      // short texts lie in the record itself
        memset(&v[LIST + 8], 0, 8); memcpy(m, v.data(), SIZE); k.real = real; k.bare = m; return NULL;
    }
    static bool Bare(uintptr_t m, const Kind& k) { return k.bare && Q(m + REC) == (uintptr_t)k.bare; }
    void All(const SBPlaced* all, int n) { for (int i = 0; i < n; i++) { auto k = kinds.find(all[i].id); if (k != kinds.end() && Bare(all[i].machine, k->second)) putHere(all[i].machine + REC, &k->second.real, 8); } now_.clear(); }
    void Tick(uintptr_t st, const SBPlaced* all, int n, const double* me, bool on, DWORD now) {      // all: what stands now, so its pointers are alive
        if (st != site) { site = st; now_.clear(); tried = 0; beat = 0; } if (++beat % 6) return; eyeKeep.Look(now); if (off || !on) { if (!now_.empty()) { All(all, n); ml->Log(MOD, "chain points: on every part again"); } return; }
        if (tried) {                                           // the very first one: does the game, and does CZ Site Build, still know it?
            int at = -1; for (int i = 0; i < n; i++) if (all[i].machine == tried) at = i; if (at >= 0 && (triedName != all[at].name || triedId != all[at].id)) { off = true; All(all, n); ml->Log(MOD, "chain points: %s was no longer known, so they stay on every part", triedName.c_str()); tried = 0; return; }
            if (at < 0) { off = true; ml->Log(MOD, "chain points: %s was gone from the list, so they stay on every part", triedName.c_str()); uintptr_t v = Q(tried + REC); for (auto& k : kinds) if (k.second.bare && v == (uintptr_t)k.second.bare) putHere(tried + REC, &k.second.real, 8); tried = 0; return; }
            if (now - triedAt < 3000) return; tried = 0; proven++; ml->Log(MOD, "chain points: %s is still known without them, going on", triedName.c_str()); }
        if (beat % 60 == 0) { std::set<uintptr_t> live; for (int i = 0; i < n; i++) live.insert(all[i].machine); for (auto w = now_.begin(); w != now_.end();) if (live.count(w->second)) ++w; else w = now_.erase(w); }
        int work = 24, fresh = 1; for (int i = 0; i < n && work; i++) {
            const SBPlaced& p = all[i]; if (!ptr(p.machine)) continue; const double dx = p.at[0] - me[0], dy = p.at[1] - me[1], dz = p.at[2] - me[2]; auto w = now_.find(p.name); if (w != now_.end() && w->second != p.machine) now_.erase(w), w = now_.end(); const bool is = w != now_.end(), hide = !p.moving && done(p.name) && !eyeKeep.has(p.name) && dx * dx + dy * dy + dz * dz > (is ? 144 : 196);
            if (hide == is) continue; Kind& k = kinds[p.id];
            if (!hide) { if (Bare(p.machine, k)) putHere(p.machine + REC, &k.real, 8); now_.erase(w); work--; continue; }
            if (k.why) continue; if (!k.bare) { if (!fresh) continue; fresh = 0; k.why = Copy(p.id, Q(p.machine + REC), Q(p.machine + REC + 8), k); if (k.why) continue; }
            if (Q(p.machine + REC) != k.real) continue; const uintptr_t b = (uintptr_t)k.bare; if (!putHere(p.machine + REC, &b, 8)) { k.why = "locked"; continue; } now_[p.name] = p.machine; work--;
            if (!proven) { tried = p.machine; triedName = p.name; triedId = p.id; triedAt = now; return; } }
        if (now - told > 60000 && proven) { told = now; std::map<std::string, int> y; int kinds_ = 0; for (auto& k : kinds) if (k.second.why) y[k.second.why]++; else if (k.second.bare) kinds_++; std::string s; for (auto& e : y) s += (s.empty() ? "" : ", ") + e.first + " " + std::to_string(e.second); ml->Log(MOD, "chain points: %zu bolted parts of %d kinds are without them; kinds left alone: %s", now_.size(), kinds_, s.empty() ? "none" : s.c_str()); }
    }
};
static EyeHide eyeHide;
