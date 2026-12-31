// Bolted together on the ground, lifted as one. Parts that hang together by their bolts, and by nothing on a foundation, are one body: when a crane takes
// one of them, or the ground under them goes, the others come along (rigid.h). On foundations nothing changes. The game that moves the parts does it
#include "rigid.h"
struct Rest { double at[3]; float yaw; bool known; double c[3]; float cy; }; static std::unordered_map<std::string, Rest> rest_;      // where each part last stood still
struct Hung { std::string name, id; uintptr_t body, machine; double at[3]; float yaw, perKg; bool awake; };      // at, yaw: its place when they were joined
struct Hoist { std::vector<Hung> p; rg::Whole w; DWORD began, still, said; int stage; std::string who; double top, y0; uintptr_t site; };      // stage 0: waking the parts up, 1: moving, 2: it lies still, but not upright: left to itself, 3: set down, every part held at its place until CZ Site Build has fixed it
static std::vector<Hoist> hoists; static std::map<std::string, DWORD> hoistNo; static bool hoistOn = true; static int hoistDone;
static bool foundation(const SBPlaced& p) { return !isPanel(p.id); }
static bool alone(const SBPlaced& p) { return !nails.count(p.name); }
// everything that hangs together with this one. false: some of it is bolted to a foundation
static bool together(int n, int from, std::vector<int>* out) {
    std::unordered_map<std::string, std::vector<int>> kids; for (auto& k : nails) if (k.second.mask) { const int p = byName(n, k.first); if (p >= 0) kids[k.second.host].push_back(p); }
    std::vector<char> in(n, 0); out->clear(); out->push_back(from); in[from] = 1; auto join = [&](int i) { if (i >= 0 && !in[i] && !all[i].moving) in[i] = 1, out->push_back(i); };
    for (size_t k = 0; k < out->size(); k++) {
        const int i = (*out)[k]; if (foundation(all[i])) return false; if (out->size() > 160) return false;
        auto nl = nails.find(all[i].name); if (nl != nails.end() && nl->second.mask) { const int h = byName(n, nl->second.host); if (h >= 0) { if (foundation(all[h])) return false; join(h); } }
        auto q = kids.find(all[i].name); if (q != kids.end()) for (int c : q->second) join(c);
        // the other ends: a beam is one post's by name, and is bolted to the other one just as well
        auto meets = [&](int p, int h) { for (int s : slotsOf(all[p].id)) { if (strcmp(SLOTS[s].host, all[h].id)) continue; double t[3]; aim(n, all[p], all[h], SLOTS[s], t, false); if (dist(all[p].at, t) < 0.07 && (SLOTS[s].face == 7 || turn(all[p].yaw, yawOf(all[h], SLOTS[s])) < 0.05)) return true; } return false; };
        for (int j = 0; j < n; j++) { if (in[j] || all[j].moving || foundation(all[j]) || fabs(all[j].at[0] - all[i].at[0]) > 16 || fabs(all[j].at[2] - all[i].at[2]) > 16 || fabs(all[j].at[1] - all[i].at[1]) > 12) continue; const bool a = nl != nails.end() && done(all[i].name), b = done(all[j].name); if ((a && meets(i, j)) || (b && meets(j, i))) join(j); }
    }
    return true;
}
static bool myOwn(uintptr_t site, uintptr_t machine) { int me_ = 0; return !(ml->version >= 5 && ml->Session && ml->Session(&me_) && ml->Simulator && ml->Simulator(site, machine) != me_); }
static void hoistIndex() { inHoist.clear(); for (size_t k = 0; k < hoists.size(); k++) for (auto& p : hoists[k].p) inHoist[p.name] = (int)k; }
static bool sleepy(const Hung& p, uintptr_t motion, bool may) { uint8_t b[2]; if (!rd(motion + 128, b, 2) || b[0] > 1 || b[1] > 1) return false; const uint8_t v = may; return b[1] == v || wr(motion + 129, &v, 1); }
// a part was moved off its place: by a crane, or by what is no longer under it. true: it and all it is bolted to move together now
static bool HoistBegin(uintptr_t site, int n, int moved, DWORD now) {
    const std::string who = all[moved].name; auto no = hoistNo.find(who); if (!hoistOn || !finder.found || (no != hoistNo.end() && now - no->second < 4000)) return false; hoistNo[who] = now;
    std::vector<int> g; if (!together(n, moved, &g) || g.size() < 2) return false; Hoist h; h.began = h.still = now; h.said = 0; h.stage = 0; h.who = who; h.site = site; h.top = 0;
    for (int i : g) { BodyRef r; Hung q; if (!tagOf(all[i].id) || !myOwn(site, all[i].machine)) { ml->Log(MOD, "%s is bolted to %s, and that one cannot come along", who.c_str(), all[i].name); return false; } if (!bodyOf(all[i], &r)) { ml->Log(MOD, "together: the body of %s was not found", all[i].name); return false; }
        q.name = all[i].name; q.id = all[i].id; q.body = r.at; q.machine = all[i].machine; q.perKg = r.m.perKg; q.awake = r.m.active != 0xFFFFFFFFu; auto s = rest_.find(q.name); if (s != rest_.end() && s->second.known && dist(s->second.at, all[i].at) < 1.2) { memcpy(q.at, s->second.at, sizeof q.at); q.yaw = s->second.yaw; } else { memcpy(q.at, all[i].at, sizeof q.at); q.yaw = all[i].yaw; } h.p.push_back(q); }
    for (auto& q : h.p) if (!q.awake) SB_Put(site, q.machine, q.at, q.yaw);      // a part that sleeps is woken by setting it down where it stands
    h.y0 = h.p[0].at[1]; hoists.push_back(h); hoistIndex(); double kg = 0; for (auto& q : h.p) kg += 1 / q.perKg; for (auto& q : h.p) hoistNo.erase(q.name); ml->Log(MOD, "together: %s moves, %zu parts with it, %.1f t", who.c_str(), h.p.size() - 1, kg / 1000); return true;
}
// their places when the whole stands upright: turned by yaw, this part at that place
static void HoistPut(uintptr_t site, Hoist& h, size_t k, const double* at, float yaw, DWORD now) {
    const Hung o = h.p[k]; const double a = remainder((double)yaw - o.yaw, 6.283185307179586);
    for (auto& q : h.p) {
        const double r[3] = { q.at[0] - o.at[0], q.at[1] - o.at[1], q.at[2] - o.at[2] }; double w[3]; SB_World(at, (float)a, r, w); const float y = (float)(q.yaw + a); SB_Put(site, q.machine, w, y); memcpy(q.at, w, sizeof w); q.yaw = y;
        { Rest R; memcpy(R.at, w, sizeof w); memcpy(R.c, w, sizeof w); R.yaw = R.cy = y; R.known = true; rest_[q.name] = R; }
        for (int i = 0; i < 2048; i++) if (all[i].machine == q.machine) { memcpy(all[i].at, w, sizeof w); all[i].yaw = y; break; } hoistNo.erase(q.name); }
    h.stage = 3; h.still = now;
}
// CZ Site Build has them, or had its time: each is on its own bolts again
static void HoistDone(Hoist& h, DWORD now) {
    for (auto& q : h.p) { auto n = nails.find(q.name); if (n != nails.end()) { Nail& N = n->second; N.since = N.last = now; N.pinTill = 0; N.pinned = false; N.falls = 0; N.hold = 0; N.puts = 0; N.tries = 0; N.told = true; } else seen.erase(q.name), setDown.insert(q.name); hoistNo.erase(q.name); }      // one that has no bolts yet may stand on a foundation now
}
static void HoistFree(Hoist& h) { for (auto& q : h.p) { BodyRef r; if (readBody(q.body, finder.posBytes, finder.motionAt, &r) && readMotion(&r) && fabs(r.m.perKg / q.perKg - 1) < 1e-3) sleepy(q, r.motion, true); } }
// the key bolts a part of it somewhere: all of it goes there. false: this part is alone
static bool HoistTo(uintptr_t site, const std::string& name, const double* at, float yaw, DWORD now) {
    auto w = inHoist.find(name); if (w == inHoist.end()) return false; Hoist& h = hoists[w->second]; for (size_t k = 0; k < h.p.size(); k++) if (h.p[k].name == name) { HoistFree(h); HoistPut(site, h, k, at, yaw, now); ml->Log(MOD, "together: %zu parts set in place with %s", h.p.size(), name.c_str()); return true; } return false;
}
static void HoistTick(uintptr_t site, int n, DWORD now) {
    static uintptr_t last; if (site != last) { last = site; hoists.clear(); inHoist.clear(); rest_.clear(); hoistNo.clear(); }
    static unsigned beat; beat++; for (int i = (int)(beat % 16); i < n; i += 16) { if (all[i].moving || !isPanel(all[i].id) || inHoist.count(all[i].name)) continue; Rest& r = rest_[all[i].name]; if (dist(r.c, all[i].at) < 0.003 && turn(r.cy, all[i].yaw) < 0.002) memcpy(r.at, r.c, sizeof r.at), r.yaw = r.cy, r.known = true; memcpy(r.c, all[i].at, sizeof r.c); r.cy = all[i].yaw; }      // still from one look to the next, a quarter of a second
    bool index = false;
    for (size_t g = 0; g < hoists.size();) {
        Hoist& h = hoists[g]; const char* over = NULL; std::vector<BodyRef> B(h.p.size()); int asleep = 0; if (h.w.p.empty()) h.w.p.resize(h.p.size());
        for (size_t k = 0; k < h.p.size() && !over; k++) { Hung& q = h.p[k]; const int i = byName(n, q.name); if (i < 0) { over = "a part is gone"; break; } if (all[i].moving) { over = "a part is in somebody's hands"; break; } if (!hoistOn) { over = "switched off"; break; } auto& r = B[k];
            if (!readBody(q.body, finder.posBytes, finder.motionAt, &r) || !readMotion(&r) || fabs(r.m.perKg / q.perKg - 1) > 1e-3) { over = "a body was lost"; break; } if (r.m.active == 0xFFFFFFFFu) asleep++; if (h.stage != 3) SB_Mine(site, q.machine);
            auto& b = h.w.p[k]; b.x = { r.pos[0], r.pos[1], r.pos[2] }; b.q = { r.q[0], r.q[1], r.q[2], r.q[3] }; b.v = { r.m.v[0], r.m.v[1], r.m.v[2] }; b.w = { r.m.w[0], r.m.w[1], r.m.w[2] }; }
        if (!over && h.stage == 0) {
            if (asleep) { if (now - h.began > 1500) over = "some parts would not wake up"; else { for (size_t k = 0; k < h.p.size(); k++) if (B[k].m.active == 0xFFFFFFFFu && (beat + k) % 20 == 0) SB_Put(site, h.p[k].machine, h.p[k].at, h.p[k].yaw); g++; continue; } }
            else { // all awake: joined at the places they had
                for (size_t k = 0; k < h.p.size(); k++) { auto& b = h.w.p[k]; const auto& m = B[k].m; const TagDef* t = tagOf(h.p[k].id.c_str()); double c[3]; SB_World(h.p[k].at, h.p[k].yaw, t->mid, c); b.m = 1 / (double)m.perKg; for (int j = 0; j < 3; j++) b.Id[j] = m.inv[j] > 1e-12 ? 1.0 / m.inv[j] : 1e9; b.If = { m.frame[0], m.frame[1], m.frame[2], m.frame[3] }; b.x = { c[0], c[1], c[2] }; b.q = { 0, sin(h.p[k].yaw / 2.0), 0, cos(h.p[k].yaw / 2.0) }; }
                h.w.Join(); for (size_t k = 0; k < h.p.size(); k++) { auto& b = h.w.p[k]; b.x = { B[k].pos[0], B[k].pos[1], B[k].pos[2] }; b.q = { B[k].q[0], B[k].q[1], B[k].q[2], B[k].q[3] }; } h.stage = 1; h.still = now; }
        }
        if (!over && h.stage == 3) {      // held where it was set down: given back what gravity takes, and a little toward its place, as one that was just bolted
            double most = 0; for (size_t k = 0; k < h.p.size(); k++) { const Hung& q = h.p[k]; const auto& b = h.w.p[k]; const TagDef* t = tagOf(q.id.c_str()); double c[3]; SB_World(q.at, q.yaw, t->mid, c); const rg::V d = rg::add({ c[0], c[1], c[2] }, b.x, -1), s = rg::vecOf(rg::qmul({ 0, sin(q.yaw / 2.0), 0, cos(q.yaw / 2.0) }, rg::conj(b.q))); most = std::max(most, std::max(rg::len(d), rg::len(s)));
                if (B[k].m.active == 0xFFFFFFFFu) continue; auto cap = [](double x, double m) { return (float)std::max(-m, std::min(m, x)); }; const float V[3] = { cap(5 * d[0], .4), cap(5 * d[1], .4) + (float)(9.81 / 60), cap(5 * d[2], .4) }, W[3] = { cap(5 * s[0], .5), cap(5 * s[1], .5), cap(5 * s[2], .5) }; wr(B[k].motion, V, 12); wr(B[k].motion + 16, W, 12); }
            if (most > 0.12 && now - h.still > 500) { h.w.fresh = true; h.w.p.clear(); h.stage = 0; h.began = now; h.w = rg::Whole(); h.top = 0; ml->Log(MOD, "together: %s goes up again", h.who.c_str()); g++; continue; }      // the crane takes it again
            if (now - h.still > 2000 && (asleep == (int)h.p.size() || now - h.still > 6000)) { HoistFree(h); HoistDone(h, now); hoists.erase(hoists.begin() + g); hoistIndex(); continue; }
            g++; continue; }
        if (!over && h.stage == 2) { if (!asleep || asleep < (int)h.p.size()) { double most = 0; for (auto& b : h.w.p) most = std::max(most, rg::len(b.v)); if (most > 0.08) { rg::V P{}; for (auto& b : h.w.p) P = rg::add(P, b.v, b.m); h.w.v = rg::mul(P, 1 / h.w.M); h.w.w = { 0, 0, 0 }; h.w.fresh = true; h.stage = 1; h.still = now; } } if (h.stage == 2) { g++; continue; } }
        if (!over) {
            h.w.Step(1 / 60.0, 9.81); if (h.w.off > 2.5 || rg::len(h.w.v) > 60) over = "it came apart";
            else {
                // a tag line at one of its ends: the pull goes to all of it
                for (auto& l : tagLines) for (auto& q : h.p) if (q.name == l.second.piece) { const int i = byName(n, q.name); const TagDef* t = tagOf(q.id.c_str()); double e[3]; eyeAt(all[i], t, l.second.eye, e); const double dx = l.second.hand[0] - e[0], dz = l.second.hand[2] - e[2], d = hypot(dx, dz); if (d > 0.3 && d > l.second.len) { const double nx = dx / d, nz = dz / d, rx = e[0] - h.w.X[0], rz = e[2] - h.w.X[2], arm = rz * nx - rx * nz, I = std::max(1.0, h.w.I0[4]), goes = (h.w.v[0] + h.w.w[1] * rz) * nx + (h.w.v[2] - h.w.w[1] * rx) * nz, per = 1 / h.w.M + arm * arm / I, F = std::min(std::min(14000.0, 0.09 * h.w.M * 9.81), std::max(0.0, (std::min(1.4, 1.6 * (d - l.second.len)) - goes) / per / 0.35)) / 60; const rg::V dv = { F * nx / h.w.M, 0, F * nz / h.w.M }; const double dw = arm * F / I; h.w.v = rg::add(h.w.v, dv); h.w.w[1] += dw; for (auto& b : h.w.p) { const rg::V a = rg::turn(h.w.R, b.rx), x = rg::add(dv, rg::cross({ 0, dw, 0 }, a)); b.V_ = b.cv = rg::add(b.V_, x); b.W_[1] += dw; b.cw = b.W_; } } for (auto& b : h.w.p) (void)b; h.w.w[1] *= exp(-0.9 / 60); }
                bool ok = true; for (size_t k = 0; k < h.p.size(); k++) { const auto& b = h.w.p[k]; for (int j = 0; j < 3; j++) ok &= std::isfinite(b.V_[j]) && std::isfinite(b.W_[j]) && fabs(b.V_[j]) < 80 && fabs(b.W_[j]) < 40; } if (!ok) over = "its speed made no sense";
                else for (size_t k = 0; k < h.p.size(); k++) { const auto& b = h.w.p[k]; if (B[k].m.active == 0xFFFFFFFFu) continue; const float V[3] = { (float)b.V_[0], (float)b.V_[1], (float)b.V_[2] }, W[3] = { (float)b.W_[0], (float)b.W_[1], (float)b.W_[2] }; wr(B[k].motion, V, 12); wr(B[k].motion + 16, W, 12); sleepy(h.p[k], B[k].motion, false); }
                h.top = std::max(h.top, h.w.off); if (!(rg::len(h.w.v) < 0.03 && rg::len(h.w.w) < 0.02 && h.w.held)) h.still = now;
                if (!over && now - h.still > 1200) {      // it stands on something and is still: upright, it is set down for good; leaning, it is left as it lies
                    const rg::V up = rg::turn(h.w.R, { 0, 1, 0 }), x = rg::turn(h.w.R, { 1, 0, 0 }); const double lean = acos(std::min(1.0, up[1])); if (lean < 0.06) {
                        const float a = (float)atan2(-x[2], x[0]); const Hung& o = h.p[0]; const TagDef* t = tagOf(o.id.c_str()); const rg::V c = h.w.placeOf(h.w.p[0]); double m[3], at[3]; const double zero[3] = { 0, 0, 0 }; SB_World(zero, o.yaw + a, t->mid, m); for (int j = 0; j < 3; j++) at[j] = c[j] - m[j]; HoistFree(h); HoistPut(site, h, 0, at, o.yaw + a, now); hoistDone++; ml->Log(MOD, "together: %zu parts set down by %s, %.0f s on the way, a part %.0f mm off at most", h.p.size(), h.who.c_str(), (now - h.began) / 1000.0, h.top * 1000); g++; continue; }
                    h.stage = 2; HoistFree(h); ml->Log(MOD, "together: %zu parts lie still, leaning by %.0f degrees", h.p.size(), lean * 57.3); }
            }
        }
        if (over) { ml->Log(MOD, "together: %s let go: %s", h.who.c_str(), over); HoistFree(h); for (auto& q : h.p) hoistNo[q.name] = now; hoists.erase(hoists.begin() + g); index = true; continue; }
        g++;
    }
    if (index) hoistIndex();
}
