// What comes down stays together as long as its bolts do. First the bolts are asked: what hangs on them is weighed against how many there are. If they hold, it all stays up; if they
// do not, they groan for a while, the longer the closer it is, and then the whole part breaks off as one body (rigid.h) and falls apart where it lands
#include "rigid.h"
struct Joint_ { int a, b; };      // two parts of a lump, bolted to each other
struct Lump { struct Part { std::string name; uintptr_t body, machine; double at[3]; float yaw, perKg; bool awake; }; std::vector<Part> p; std::vector<Joint_> j; rg::Whole w; int stage, gen; DWORD began, still, free; rg::V out; double fastest; std::set<std::string> tips; }; static std::vector<Lump> lumps_;
struct Strain { std::vector<std::string> p; std::vector<Joint_> j; DWORD at, due, creak; double load, cap; rg::V out; std::map<std::string, std::pair<rg::V, float>> home; }; static std::vector<Strain> strains_; static std::set<std::string> strained_;      // strained_: held by its bolts alone since something was cut
static void bendIt(const char* name, const char* id, double speed); static void sagAdd(int n, const std::string& post, const double* at, double ratio, DWORD now, DWORD due);      // bend.h
// what it sounds like when this one lands: a sheet slaps, a beam or a post bounces and rings, a window breaks
static void landSnd(const char* id, const double* at, double gain) {
    const char* p = !strncmp(id, "stl_cut_", 8) ? id + 8 : ""; const bool flat = *p == 'w' || *p == 'r' || *p == 'd' || strstr(id, "wall") || strstr(id, "_win") || strstr(id, "glass") || strstr(id, "deck") || strstr(id, "roof") || strstr(id, "door") || strstr(id, "gate") || strstr(id, "_sky") || strstr(id, "_open") || strstr(id, "slab");
    SndAll(flat ? "sheet" : "beam", at, gain); if (strstr(id, "_win") || strstr(id, "glass") || strstr(id, "_sky")) SndAll("glass", at, gain);
}
static double holdOn = 1.6; static double yields() { return holdOn; }      // bolts groan before they go: over what they are good for they still hang on. Only well over it do they go
static double boltKg = 1000;      // what one bolted end carries, with nothing under the piece. The setting "bolts"
static bool meets_(int n, int p, int h) { for (int s : slotsOf(all[p].id)) { if (strcmp(SLOTS[s].host, all[h].id)) continue; double t[3]; aim(n, all[p], all[h], SLOTS[s], t, false); if (dist(all[p].at, t) < 0.09 && (SLOTS[s].face == 7 || turn(all[p].yaw, yawOf(all[h], SLOTS[s])) < 0.06)) return true; } return false; }
static bool near_(int a, int b) { return fabs(all[a].at[0] - all[b].at[0]) < 16 && fabs(all[a].at[2] - all[b].at[2]) < 16 && fabs(all[a].at[1] - all[b].at[1]) < 12; }
static float rnd_() { static unsigned r = 91; r = r * 1103515245u + 12345u; return ((r >> 16) & 1023) / 1023.0f; }
// a sleeping or a waking body kept where it is: gravity given back, and a little toward its place
static void holdThere(const BodyRef& r, const SBPlaced& p, const rg::V& at, float yaw) {
    if (r.m.active == 0xFFFFFFFFu) return; double up[3]; const double lean = leans(r, up); float V[3], W[3] = { (float)std::max(-.5, std::min(.5, lean > 1e-4 ? -5.0 * up[2] : 0.)), (float)std::max(-.3, std::min(.3, 5.0 * remainder((double)yaw - p.yaw, 6.283185307179586))), (float)std::max(-.5, std::min(.5, lean > 1e-4 ? 5.0 * up[0] : 0.)) };
    for (int c = 0; c < 3; c++) V[c] = (float)((c == 1 ? 9.81 / 60 : 0) + std::max(-.4, std::min(.4, 5.0 * (at[c] - p.at[c])))); wr(r.motion, V, 12); wr(r.motion + 16, W, 12);
}
static void single(const std::string& name, const rg::V& out, DWORD now, bool awake);      // one part that falls by itself (shear.h)
static bool tied_(int n, int a, int b);      // shear.h: these two are bolted to each other, or were cut from what was
static void lumpEnd(Lump& L) { for (auto& q : L.p) { BodyRef r; if (readBody(q.body, finder.posBytes, finder.motionAt, &r) && readMotion(&r) && fabs(r.m.perKg / q.perKg - 1) < 1e-3) rests(r.motion, true); } }
static void lumpStart(uintptr_t site, int n, Strain s, DWORD now) {
    for (bool more = true; more;) { more = false; for (auto& k : nails) { if (k.second.slot != KEEP) continue; int at = -1; for (size_t q = 0; q < s.p.size(); q++) if (s.p[q] == k.second.host) at = (int)q; if (at < 0) continue; const std::string who = k.first; s.j.push_back({ (int)s.p.size(), at }); s.p.push_back(who); nails.erase(who); kept_.erase(who); strained_.erase(who); more = true; break; } }      // what hangs on it by a cut end goes with it
    Lump L; L.stage = 0; L.gen = 0; L.began = L.still = now; L.free = 0; L.out = s.out; L.fastest = 0; std::vector<int> to(s.p.size(), -1);
    for (size_t k = 0; k < s.p.size(); k++) { const int i = byName(n, s.p[k]); BodyRef r; if (i < 0 || all[i].moving) continue; if (s.p.size() < 2 || !bodyAny(all[i], &r)) { single(s.p[k], s.out, now, false); continue; } Lump::Part q; q.name = s.p[k]; q.body = r.at; q.machine = all[i].machine; memcpy(q.at, all[i].at, sizeof q.at); q.yaw = all[i].yaw; q.perKg = r.m.perKg; q.awake = awake_(r); to[k] = (int)L.p.size(); L.p.push_back(q); }
    for (auto& q : s.j) if (to[q.a] >= 0 && to[q.b] >= 0) L.j.push_back({ to[q.a], to[q.b] }); if (L.p.size() < 2) { for (auto& q : L.p) single(q.name, s.out, now, false); return; }
    double kg = 0; for (auto& q : L.p) kg += 1 / q.perKg; ml->Log(MOD, "shear: %zu parts break off in one, %.1f t", L.p.size(), kg / 1000); lumps_.push_back(L);
}
// it hit something: the bolts between its parts go, the harder the hit the more of them. What is still joined falls on together
static void lumpBreak(int n, Lump& L, double hit, DWORD now, std::vector<Lump>* more) {
    std::vector<int> g(L.p.size()); for (size_t k = 0; k < g.size(); k++) g[k] = (int)k; auto root = [&](int k) { while (g[k] != k) k = g[k] = g[g[k]]; return k; }; const double keep = L.gen >= 3 ? 0 : exp(-hit / 11.0); std::vector<Joint_> left; for (auto& q : L.j) if (rnd_() < keep) { g[root(q.a)] = root(q.b); left.push_back(q); }
    std::map<int, std::vector<int>> C; for (size_t k = 0; k < g.size(); k++) C[root((int)k)].push_back((int)k); int alone = 0;
    for (auto& c : C) { if (c.second.size() < 2) { const auto& q = L.p[c.second[0]]; BodyRef r; if (readBody(q.body, finder.posBytes, finder.motionAt, &r) && readMotion(&r)) rests(r.motion, true); single(q.name, L.out, now, true); alone++; continue; }
        Lump M; M.stage = 2; M.gen = L.gen + 1; M.began = M.still = now; M.free = now; M.out = L.out; M.fastest = 0; std::map<int, int> to; for (int k : c.second) { to[k] = (int)M.p.size(); M.p.push_back(L.p[k]); } for (auto& q : left) if (to.count(q.a) && to.count(q.b)) M.j.push_back({ to[q.a], to[q.b] }); more->push_back(M); }
    ml->Log(MOD, "shear: it lands at %.1f m/s: %zu parts still bolted together in %zu lumps, %d by themselves", hit, L.p.size() - alone, C.size() - alone, alone);
}
static void LumpTick(uintptr_t site, int n, DWORD now) {
    for (size_t k = 0; k < strains_.size();) {
        Strain& s = strains_[k]; const bool over = (int)(now - s.due) >= 0; int there = 0; for (auto& q : s.p) { const int i = byName(n, q); if (i < 0) continue; there++; if (over) continue; quiet_.insert(q); BodyRef r; auto h = s.home.find(q); if (h != s.home.end() && bodyAny(all[i], &r) && awake_(r)) { const double u = std::min(1.0, (now - s.at) / std::max(1.0, (double)(s.due - s.at))); rg::V at = h->second.first; at[1] -= 0.05 * u * u; holdThere(r, all[i], at, h->second.second); } }
        if (!over && there) { if ((int)(now - s.creak) >= 0) { const double u_ = std::min(1.0, (now - s.at) / std::max(1.0, (double)(s.due - s.at))); s.creak = now + 160 + (DWORD)((300 + 800 * (1 - u_)) * rnd_()); const int i = byName(n, s.p[(size_t)(rnd_() * (s.p.size() - 1))]); if (i >= 0) SndAll(rnd_() < 0.5 ? "groan" : "bolt", all[i].at, 0.4 + 0.5 * u_ + 0.2 * rnd_());      // it groans, and one bolt after the other goes, faster and faster
                } k++; continue; }
        const Strain S = s; strains_.erase(strains_.begin() + k); if (there) { const double* a_ = all[std::max(0, byName(n, S.p[0]))].at; SndAll("bolt", a_, 1.3); if (S.p.size() > 1) { SndAll("groan", a_, 1.4); for (int q = 1; q < 5 && q < (int)S.p.size(); q++) { const int i = byName(n, S.p[q]); if (i >= 0) Snd("bolt", all[i].at, 0.8 + 0.4 * rnd_(), 40 + 70 * q + (int)(60 * rnd_())); } } lumpStart(site, n, S, now); }
    }
    std::vector<Lump> more;
    for (size_t g = 0; g < lumps_.size();) {
        Lump& L = lumps_[g]; const char* over = NULL; std::vector<BodyRef> B(L.p.size());
        for (size_t k = 0; k < L.p.size();) { auto& q = L.p[k]; const int i = byName(n, q.name); auto& r = B[k]; const bool ok = i >= 0 && !all[i].moving && !nails.count(q.name) && readBody(q.body, finder.posBytes, finder.motionAt, &r) && readMotion(&r) && fabs(r.m.perKg / q.perKg - 1) < 1e-3; if (ok) { if (L.stage == 0) q.awake = rouse(site, all[i], &r); else SB_Mine(site, q.machine); k++; continue; }
            L.p.erase(L.p.begin() + k); B.erase(B.begin() + k); std::vector<Joint_> J; for (auto j : L.j) if (j.a != (int)k && j.b != (int)k) J.push_back({ j.a - (j.a > (int)k), j.b - (j.b > (int)k) }); L.j.swap(J); if (L.stage == 1) { L.stage = 2; } L.w.p.clear(); }
        if (L.p.size() < 2) over = "nothing left of it";
        if (!over && L.stage == 0) {      // waking up. What will not is left out and falls by itself
            size_t asleep = 0; for (auto& q : L.p) asleep += !q.awake; if (asleep && now - L.began < 1500) { for (size_t k = 0; k < L.p.size(); k++) if (L.p[k].awake) { const float V[3] = { 0, (float)(9.81 / 60 - .06), 0 }, Z[3] = { 0, 0, 0 }; wr(B[k].motion, V, 12); wr(B[k].motion + 16, Z, 12); } g++; continue; }      // those that are awake sink a little: one that is kept quite still falls asleep again
            if (asleep) { ml->Log(MOD, "shear: %zu of %zu parts did not wake up in time: they fall by themselves", asleep, L.p.size()); for (size_t k = 0; k < L.p.size(); k++) if (!L.p[k].awake) { single(L.p[k].name, L.out, now, false); L.p[k].perKg = -1; } g++; L.began = now; continue; }      // a wrong weight: the next tick drops it
            L.stage = 1; L.free = now + 450; L.w = rg::Whole(); L.w.p.clear();
        }
        if (!over) {
            const bool join = L.w.p.size() != L.p.size(); if (join) L.w.p.assign(L.p.size(), rg::Part()); double hit = 0;
            for (size_t k = 0; k < L.p.size(); k++) { auto& b = L.w.p[k]; const auto& r = B[k]; const auto& m = r.m; b.x = { r.pos[0], r.pos[1], r.pos[2] }; b.q = { r.q[0], r.q[1], r.q[2], r.q[3] }; b.v = { m.v[0], m.v[1], m.v[2] }; b.w = { m.w[0], m.w[1], m.w[2] }; if (!join) { rg::V d = rg::add(b.v, b.cv, -1); d[1] += 9.81 / 60; hit = std::max(hit, rg::len(d)); } if (join) { b.m = 1 / (double)m.perKg; for (int j = 0; j < 3; j++) b.Id[j] = m.inv[j] > 1e-12 ? 1.0 / m.inv[j] : 1e9; b.If = { m.frame[0], m.frame[1], m.frame[2], m.frame[3] }; } }
            if (join) { L.w.Join(); if (L.stage == 1) { L.w.v = { L.out[0] * .8, -.2, L.out[2] * .8 }; const rg::V a = rg::cross({ 0, 1, 0 }, L.out); L.w.w = rg::mul(a, .32); } }      // the outer side goes first
            const bool off = L.stage == 1 && (int)(now - L.free) < 0; if (off) { if (!join) { L.w.v[1] -= 9.81 / 60; L.w.X = rg::add(L.w.X, L.w.v, 1 / 60.0); L.w.R = rg::spun(L.w.R, L.w.w, 1 / 60.0); } L.w.fresh = true; }      // it tears itself loose: nothing it touches stops it yet
            L.fastest = std::max(L.fastest, rg::len(L.w.v)); if (!off && !join && hit > (L.gen ? 3.2 : 2.6) && L.fastest > 2) { for (auto& r : B) rests(r.motion, true); double at[3] = { L.w.X[0], L.w.X[1], L.w.X[2] }; SndAll("boom", at, std::min(1.7, (.45 + hit * .09) * (L.w.M > 6000 ? 1.15 : L.w.M > 2500 ? .9 : .65))); for (auto& q : L.p) { const int i = byName(n, q.name); if (i >= 0) bendIt(q.name.c_str(), all[i].id, std::max(hit, L.fastest * .8)); } for (auto& q : L.p) { const int i = byName(n, q.name); if (i >= 0 && (strstr(all[i].id, "_win") || strstr(all[i].id, "glass"))) { SndAll("glass", at, 1.2); break; } } lumpBreak(n, L, std::max(hit, L.fastest * .8), now, &more); lumps_.erase(lumps_.begin() + g); continue; }
            L.w.Step(1 / 60.0, 9.81); bool ok = rg::len(L.w.v) < 60 && L.w.off < 3; for (auto& b : L.w.p) for (int j = 0; j < 3; j++) ok &= std::isfinite(b.V_[j]) && std::isfinite(b.W_[j]) && fabs(b.V_[j]) < 60 && fabs(b.W_[j]) < 30; if (!ok) over = "it came apart";
            else for (size_t k = 0; k < L.p.size(); k++) { const auto& b = L.w.p[k]; if (B[k].m.active == 0xFFFFFFFFu) continue; const float V[3] = { (float)b.V_[0], (float)b.V_[1], (float)b.V_[2] }, W[3] = { (float)b.W_[0], (float)b.W_[1], (float)b.W_[2] }; wr(B[k].motion, V, 12); wr(B[k].motion + 16, W, 12); rests(B[k].motion, false); }
            if (!(rg::len(L.w.v) < .06 && rg::len(L.w.w) < .05)) L.still = now; if (now - L.still > 900 || now - L.began > 12000) over = "it lies still";
        }
        if (over) { lumpEnd(L); lumps_.erase(lumps_.begin() + g); continue; } g++;
    }
    for (auto& m : more) lumps_.push_back(m);
}
