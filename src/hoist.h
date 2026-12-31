// Bolted together on the ground, lifted as one. Parts that hang together by their bolts, and by nothing on a foundation, are one body: when a crane takes
// one of them, or the ground under them goes, the others come along (rigid.h). On foundations nothing changes. The game that moves the parts does it
#include "rigid.h"
struct Rest { double at[3]; float yaw; bool known; double c[3]; float cy; }; static std::unordered_map<std::string, Rest> rest_;      // where each part last stood still
struct Hung { std::string name, id; uintptr_t body, machine; double at[3]; float yaw, perKg; bool awake; float inv[3]; double heft = 1, pull = 0; rg::V tug{}; bool hook = false; };      // at, yaw: its place when they were joined. heft: how many times its own mass its body has now; pull: how hard something tugs at it, lately
struct Hoist { std::vector<Hung> p; rg::Whole w; DWORD began, still, said; int stage; std::string who; double top, y0; uintptr_t site; bool manual; int t; double ease = 1; struct { bool on = false; std::string part, host; int slot, end, corner; DWORD since, said; } dock; std::string by; std::set<std::string> feet; DWORD calm = 0; double low = 1e9, near_ = 1e9; DWORD nearer = 0; };      // hook: a chain holds this part; low: how high the middle was when it stood on the ground      // manual: somebody freed it with the key, and it stays so until it is bolted or set down
           // stage 0: waking the parts up, 1: moving, 2: it lies still, but not upright: left to itself, 3: set down, every part held at its place until CZ Site Build has fixed it, 5: on its way there, still as one
static int sectionN;      // how many pieces are in all[] this tick
static std::vector<Hoist> hoists; static std::map<std::string, DWORD> hoistNo; static bool hoistOn = true; static int hoistDone;
static bool braced(const std::string& name) { auto k = nails.find(name); return k != nails.end() && k->second.slot == KEEP && k->second.host == name; }      // it stands by its braces: its own host
static bool foundation(const SBPlaced& p) { return !isPanel(p.id); }
static bool alone(const SBPlaced& p) { return !nails.count(p.name); }
// which sides of which assembly stands this part is bolted at. Parts of one span have nothing in common but the stands they lie on: they are one section, and what lies on the other side of a stand is the next one
static void standsOf(int n, int i, const std::vector<int>& S, std::set<std::pair<int, int>>* out) {
    auto nl = nails.find(all[i].name); if (nl == nails.end() || !nl->second.mask) return; const int o0 = byName(n, nl->second.host); if (o0 < 0 || !stand_(all[o0].id)) return; const bool hall = hallBase(all[o0].id); int by[2] = { -1, -1 }; double far_[2] = { 24.5, 24.5 };
    for (int o : S) { if (strcmp(all[o].id, all[o0].id) || fabs(all[o].at[0] - all[i].at[0]) > 26 || fabs(all[o].at[2] - all[i].at[2]) > 26) continue;
        if (hall) { bool on = o == o0; for (int s : slotsOf(all[i].id)) { if (on) break; if (strcmp(SLOTS[s].host, all[o].id)) continue; double t[3]; aim(n, all[i], all[o], SLOTS[s], t, false); on = dist(all[i].at, t) < .12; } if (on) out->insert({ o, 0 }); continue; }
        const double dx = all[i].at[0] - all[o].at[0], dz = all[i].at[2] - all[o].at[2], C = cos(all[o].yaw), Z = sin(all[o].yaw), x = dx * C - dz * Z, z = dx * Z + dz * C; if (fabs(x) > 7 || fabs(all[o].at[1] - all[o0].at[1]) > .3 || fabs(sin(all[o].yaw - all[o0].yaw)) > .05) continue;
        const int k = z > 0; if (fabs(z) < far_[k]) far_[k] = fabs(z), by[k] = o; }      // the stands in front of it and behind it: between those two lies its span
    for (int k = 0; k < 2; k++) if (by[k] >= 0) out->insert({ by[k], k ? 1 : -1 });
}
// everything that hangs together with this one. false: some of it is bolted to a foundation. stands: an assembly stand is none
static bool together(int n, int from, std::vector<int>* out, bool stands = false) {
    std::vector<int> St; std::map<std::pair<int, int>, std::vector<int>> lie; if (stands) { for (int j = 0; j < n; j++) if (stand_(all[j].id) && !all[j].moving) St.push_back(j); if (!St.empty()) for (int j = 0; j < n; j++) if (isPanel(all[j].id) && !all[j].moving) { std::set<std::pair<int, int>> w; standsOf(n, j, St, &w); for (auto& q : w) lie[q].push_back(j); } }
    std::unordered_map<std::string, std::vector<int>> kids; for (auto& k : nails) if (k.second.mask) { const int p = byName(n, k.first); if (p >= 0) kids[k.second.host].push_back(p); }
    std::vector<char> in(n, 0); out->clear(); out->push_back(from); in[from] = 1; auto join = [&](int i) { if (i >= 0 && !in[i] && !all[i].moving) in[i] = 1, out->push_back(i); };
    for (size_t k = 0; k < out->size(); k++) {
        const int i = (*out)[k]; if (foundation(all[i])) return false; if (out->size() > 160) return false;
        auto nl = nails.find(all[i].name); if (nl != nails.end() && nl->second.mask) { const int h = byName(n, nl->second.host); if (h >= 0 && !(stands && stand_(all[h].id))) { if (foundation(all[h])) return false; join(h); } }
        if (!St.empty()) { std::set<std::pair<int, int>> w; standsOf(n, i, St, &w); for (auto& e : w) for (int j : lie[e]) join(j); }
        auto q = kids.find(all[i].name); if (q != kids.end()) for (int c : q->second) join(c);
        // the other ends: a beam is one post's by name, and is bolted to the other one just as well
        auto meets = [&](int p, int h) { for (int s : slotsOf(all[p].id)) { if (strcmp(SLOTS[s].host, all[h].id)) continue; double t[3]; aim(n, all[p], all[h], SLOTS[s], t, false); if (dist(all[p].at, t) < 0.07 && (SLOTS[s].face == 7 || turn(all[p].yaw, yawOf(all[h], SLOTS[s])) < 0.05)) return true; } return false; };
        for (int j = 0; j < n; j++) { if (in[j] || all[j].moving || foundation(all[j]) || fabs(all[j].at[0] - all[i].at[0]) > 16 || fabs(all[j].at[2] - all[i].at[2]) > 16 || fabs(all[j].at[1] - all[i].at[1]) > 12) continue; const bool a = nl != nails.end() && done(all[i].name), b = done(all[j].name); if ((a && meets(i, j)) || (b && meets(j, i))) join(j); }
    }
    return true;
}
static bool myOwn(uintptr_t site, uintptr_t machine) { int me_ = 0; return !(ml->version >= 5 && ml->Session && ml->Session(&me_) && ml->Simulator && ml->Simulator(site, machine) != me_); }
static void hoistIndex() { inHoist.clear(); for (size_t k = 0; k < hoists.size(); k++) for (auto& p : hoists[k].p) inHoist[p.name] = (int)k; }
static bool sleepy(const Hung& p, uintptr_t motion, bool may) { (void)p; return rests(motion, may); }
// the crane is to feel all of it. A chain feels the one part it is hooked to, so that part takes the mass of the whole for as long as it hangs, two chains half of it each. Everything
// is checked by what is there now, and given back before anything else happens to the parts
static bool itself(const Hung& p, const BodyRef& r) { return fabs(r.m.perKg / (p.perKg / p.heft) - 1) < 1e-3; }
static bool heft(Hung& p, const BodyRef& r, double times) {
    const float m = (float)(p.perKg / times), I[3] = { (float)(p.inv[0] / times), (float)(p.inv[1] / times), (float)(p.inv[2] / times) }; if (!wr(r.motion + offsetof(Motion, inv), I, 12)) return false;
    if (!wr(r.motion + offsetof(Motion, perKg), &m, 4)) return false; p.heft = times; if (times == 1) heft_.erase(p.name); else heft_[p.name] = times; return true;
}
static void Hefts(Hoist& h, const std::vector<BodyRef>& B) {
    double most = 0; for (size_t k = 0; k < h.p.size(); k++) { Hung& q = h.p[k]; const auto& b = h.w.p[k]; q.pull += ((b.pushed ? b.took : 0) - q.pull) * .1; for (int j = 0; j < 3; j++) q.tug[j] += ((b.pushed ? b.tug[j] : 0) - q.tug[j]) * .1; most = std::max(most, q.pull); }
    if (h.low > 1e8) h.low = h.w.X[1]; if (h.w.X[1] > h.low + .3 && !h.dock.on && most * 60 > 1000) for (auto& q : h.p) q.hook = q.pull > .2 * most;      // in the air nothing but chains pulls at it. Later the ground does too
    int on = 0; for (auto& q : h.p) on += most > 0 && q.pull > .25 * most; if (!on) return; if (h.w.pushes && h.w.gave > 1) h.ease = std::max(.12, std::min(1.5, h.ease * (1 + .02 * std::max(-.5, std::min(.5, h.w.used / h.w.gave - 1)))));      // the hook gave a little more than the whole needed, or less: that much lighter, or heavier
    for (size_t k = 0; k < h.p.size(); k++) { Hung& q = h.p[k]; const double own = 1 / (double)q.perKg, want = q.pull > .25 * most ? std::max(.4, h.w.M / on / own * h.ease) : 1; if (fabs(want / q.heft - 1) > .02) heft(q, B[k], want); }
}
// a part was moved off its place: by a crane, or by what is no longer under it. true: it and all it is bolted to move together now
static bool HoistBegin(uintptr_t site, int n, int moved, DWORD now, bool manual = false, const std::vector<int>* these = 0) {      // these: known already
    const std::string who = all[moved].name; auto no = hoistNo.find(who); if (!(hoistOn || manual) || !finder.found || (!manual && no != hoistNo.end() && now - no->second < 4000)) return false; hoistNo[who] = now;
    std::vector<int> g; if (these) g = *these; else if (!together(n, moved, &g)) return false; if (g.size() < 2) return false; Hoist h; h.began = h.still = now; h.said = 0; h.stage = 0; h.who = who; h.site = site; h.top = 0; h.manual = manual; h.t = 0;
    for (int i : g) { BodyRef r; Hung q; if (!tagOf(all[i].id) || !myOwn(site, all[i].machine)) { ml->Log(MOD, "%s is bolted to %s, and that one cannot come along", who.c_str(), all[i].name); return false; } if (!bodyOf(all[i], &r)) { ml->Log(MOD, "together: the body of %s was not found", all[i].name); return false; }
        q.name = all[i].name; q.id = all[i].id; q.body = r.at; q.machine = all[i].machine; q.perKg = r.m.perKg; memcpy(q.inv, r.m.inv, sizeof q.inv); q.awake = r.m.active != 0xFFFFFFFFu; auto s = rest_.find(q.name); if (s != rest_.end() && s->second.known && dist(s->second.at, all[i].at) < 1.2) { memcpy(q.at, s->second.at, sizeof q.at); q.yaw = s->second.yaw; } else { memcpy(q.at, all[i].at, sizeof q.at); q.yaw = all[i].yaw; } h.p.push_back(q); }
    h.y0 = h.p[0].at[1]; hoists.push_back(h); hoistIndex(); double kg = 0; for (auto& q : h.p) kg += 1 / q.perKg; for (auto& q : h.p) hoistNo.erase(q.name); ml->Log(MOD, "together: %s moves, %zu parts with it, %.1f t", who.c_str(), h.p.size() - 1, kg / 1000); return true;
}
// their places when the whole stands upright: turned by yaw, this part at that place
static void HoistPut(uintptr_t site, Hoist& h, size_t k, const double* at, float yaw, DWORD now) {
    const Hung o = h.p[k]; const double a = remainder((double)yaw - o.yaw, 6.283185307179586);
    for (auto& q : h.p) {
        const double r[3] = { q.at[0] - o.at[0], q.at[1] - o.at[1], q.at[2] - o.at[2] }; double w[3]; SB_World(at, (float)a, r, w); const float y = (float)(q.yaw + a); memcpy(q.at, w, sizeof w); q.yaw = y;
        { Rest R; memcpy(R.at, w, sizeof w); memcpy(R.c, w, sizeof w); R.yaw = R.cy = y; R.known = true; rest_[q.name] = R; } { auto kp = kept_.find(q.name); if (kp != kept_.end()) { memcpy(kp->second.at, w, sizeof w); kp->second.yaw = y; keptNew = true; } }
        for (int i = 0; i < 2048; i++) if (all[i].machine == q.machine) { memcpy(all[i].at, w, sizeof w); all[i].yaw = y; break; } hoistNo.erase(q.name); }
    h.near_ = 1e9; h.nearer = now; h.said = 0; h.stage = h.w.p.size() == h.p.size() && !h.w.fresh ? 5 : 3; h.still = now; h.t = 0;      // put there by HoistTick, once CZ no longer takes them for ours
}
// CZ Site Build has them, or had its time: each is on its own bolts again
static void HoistFeet(Hoist& h, DWORD now, bool ground);
static void HoistDone(Hoist& h, DWORD now) {
    HoistFeet(h, now, false);
    for (auto& q : h.p) { auto n = nails.find(q.name); if (n != nails.end()) { Nail& N = n->second; N.since = N.last = now; N.pinTill = 0; N.pinned = N.slot == KEEP; N.falls = 0; N.hold = 0; N.puts = 0; N.tries = 0; N.told = true; } else seen.erase(q.name), setDown.insert(q.name); hoistNo.erase(q.name); }      // one that has no bolts yet may stand on a foundation now
}
static void HoistFree(Hoist& h) { for (auto& q : h.p) { BodyRef r; if (readBody(q.body, finder.posBytes, finder.motionAt, &r) && readMotion(&r) && itself(q, r)) { sleepy(q, r.motion, true); if (q.heft != 1) heft(q, r, 1); } heft_.erase(q.name); q.heft = 1; q.pull = 0; } }
// the key bolts a part of it somewhere: all of it goes there. false: this part is alone
static bool HoistTo(uintptr_t site, const std::string& name, const double* at, float yaw, DWORD now) {
    auto w = inHoist.find(name); if (w == inHoist.end()) return false; Hoist& h = hoists[w->second]; for (size_t k = 0; k < h.p.size(); k++) if (h.p[k].name == name) { HoistFree(h); HoistPut(site, h, k, at, yaw, now); ml->Log(MOD, "together: %zu parts set in place with %s", h.p.size(), name.c_str()); return true; } return false;
}
static bool sameLift(int a, int b) { if (inHoist.empty()) return false; auto x = inHoist.find(all[a].name), y = inHoist.find(all[b].name); return x != inHoist.end() && y != inHoist.end() && x->second == y->second; }
static bool liftFar(int i, const double* t) { return !inHoist.empty() && fabs(t[1] - all[i].at[1]) > 1 && inHoist.count(all[i].name); }      // one part on the ground is raised to its place by hand. A section is not: that is what the crane is for
// how much too high the chains hold it for this place, m: what the hook has to come down before it can sit there. Every chain pulls along its own line
static double HoistHigh(const Hoist& h, size_t k0, const double* at, float yaw) {
    const Hung& o = h.p[k0]; const double a = remainder((double)yaw - o.yaw, 6.283185307179586); double most = 0, high = 0; for (auto& q : h.p) if (q.hook) most = std::max(most, q.pull); double up = 0; for (auto& q : h.p) if (q.hook) up += q.tug[1]; if (most * 60 < 1000 || up * 60 < .55 * 9.81 * h.w.M) return 0;      // something else carries most of it: the chains are as good as slack
    for (size_t k = 0; k < h.p.size(); k++) {
        const Hung& q = h.p[k]; const double l = rg::len(q.tug); if (!q.hook || q.pull < .25 * most || l < .3 * q.pull || q.tug[1] < .3 * l) continue; const TagDef* t = tagOf(q.id.c_str()); double e[3] = { t->mid[0], t->mid[1], t->mid[2] }; for (auto& y : EYESOF) if (!strcmp(y.id, q.id.c_str()) && y.n) for (int j = 0; j < 3; j++) e[j] = EYEPTS[y.from][j];
        const auto& b = h.w.p[k]; const rg::V is = rg::add(b.x, rg::turn(b.q, { e[0] - t->mid[0], e[1] - t->mid[1], e[2] - t->mid[2] })); const double r[3] = { q.at[0] - o.at[0], q.at[1] - o.at[1], q.at[2] - o.at[2] }; double w[3], to[3]; SB_World(at, (float)a, r, w); SB_World(w, (float)(q.yaw + a), e, to);
        double d = 0; for (int j = 0; j < 3; j++) d += (is[j] - to[j]) * q.tug[j] / l; high = std::max(high, d); }
    return high;
}
static void keepIt(const std::string& name, const double* at, float yaw, const std::string& host, int full, DWORD now);      // shear.h
// a span and a hall frame are the same from both ends
static bool bothWays(const char* id) { static const char* const L[] = { "stl_girder", "stl_slab", "stl_rail", "stl_tside", "stl_bowarch", "stl_truss", "stl_colm" }; for (auto q : L) if (!strncmp(id, q, strlen(q))) return true; return false; }
// parts that lay on assembly stands have lost their hosts. Where they are now: on piers or bases, bolted to those; else on the ground, held together by the first of them (ground), or by the one that was bolted (not ground)
static void HoistFeet(Hoist& h, DWORD now, bool ground) {
    if (h.feet.empty()) return; const int n = sectionN; std::string root; size_t real = 0; auto lost = [&](const Hung& q) { if (!h.feet.count(q.name) || colTall(q.id.c_str()) > 0) return false; auto k = nails.find(q.name); return k == nails.end() || (k->second.slot == KEEP && inHoist.count(k->second.host)); };
    for (auto& q : h.p) { if (!lost(q)) continue; const int i = byName(n, q.name); if (i < 0) continue; bool ok = false; const int full = fullOf(q.id.c_str());
        for (int turned = 0; turned < 2 && !ok; turned++) { if (turned && !bothWays(q.id.c_str())) break; for (int s : slotsOf(q.id.c_str())) { for (int o = 0; o < n && !ok; o++) { if (strcmp(all[o].id, SLOTS[s].host) || all[o].moving || h.feet.count(all[o].name) || sameLift(i, o)) continue; double w[3]; aim(n, all[i], all[o], SLOTS[s], w, false); if (dist(w, q.at) > .25 || turn(q.yaw, yawOf(all[o], SLOTS[s]) + (turned ? 3.141592653589793 : 0)) > .1) continue;
            kept_.erase(q.name); if (turned) keepIt(q.name, q.at, q.yaw, all[o].name, full, now); else if (!taken(all[o].name, s)) nails[q.name] = { all[o].name, s, 0, now, now, true, full, full }; else continue; ok = true; } if (ok) break; } }
        if (ok) { real++; if (root.empty()) root = q.name; } }
    if (!real && !ground) { for (auto& q : h.p) if (q.name == h.by) root = q.name; if (root.empty()) return; }
    for (auto& q : h.p) if (lost(q)) { if (root.empty()) root = q.name; keepIt(q.name, q.at, q.yaw, root, fullOf(q.id.c_str()), now); }
    if (!ground && !h.by.empty() && h.feet.count(h.by)) { auto k = nails.find(h.by); if (k != nails.end() && k->second.mask != k->second.full) { k->second.mask = k->second.full; k->second.corners = 0; const int i = byName(n, h.by); if (i >= 0) keepBolts(all[i], k->second); } }      // the one the key was pressed at, too: all of its ends
    if (real) ml->Log(MOD, "section: %zu of its parts are on their own bolts", real);
}
// which way it is to stand there. A post is the same from all four sides, so the section keeps the way it hangs, to the nearest quarter turn
static float dockYaw(const SBPlaced& p, const SBPlaced& h, const Slot& s) { const double y = yawOf(h, s); return (float)(colTall(p.id) > 0 ? y + 1.5707963267948966 * round(remainder(p.yaw - y, 6.283185307179586) / 1.5707963267948966) : bothWays(p.id) && fabs(remainder(p.yaw - y, 6.283185307179586)) > 1.5707963267948966 ? y + 3.141592653589793 : y); }
// it goes on: all of it to its place, and the bolts in. Its other feet that stand on something the kit knows are bolted there too
static bool HoistOn(uintptr_t site, int n, int p, int h, int slot, int end, int corner, const double* t, DWORD now, std::string* say) {
    const SBPlaced P = all[p]; const std::string host = all[h].name; const float yaw = dockYaw(P, all[h], SLOTS[slot]); const int full = fullOf(P.id); if (!HoistTo(site, P.name, t, yaw, now)) return false; Hoist& H = hoists[inHoist[P.name]]; H.by = P.name; H.dock.on = false; ml->Log(MOD, "section: %s goes on %s", P.name, host.c_str());
    if (turn(yaw, yawOf(all[h], SLOTS[slot])) > .1) keepIt(P.name, t, yaw, host, full, now), *say = "Bolted";      // turned a quarter to it: held by the way it stands, not by the way its host does
    else { nails[P.name] = { host, slot, 0, now, now, false, 0, full }; Nail& k = nails[P.name]; settled(P, t, yaw, end, corner); const bool d = turnBolts(k, P.id, end, corner); SBPlaced to = P; memcpy(to.at, t, sizeof to.at); keepBolts(to, k); *say = boltsSay(k, P.id, end, d); }
    for (auto& q : H.p) { if (colTall(q.id.c_str()) <= 0 || nails.count(q.name)) continue; const int i = byName(n, q.name); if (i < 0) continue; bool ok = false; for (int s : slotsOf(q.id.c_str())) for (int o = 0; o < n && !ok; o++) { if (strcmp(all[o].id, SLOTS[s].host) || all[o].moving || sameLift(i, o)) continue; double w[3]; aim(n, all[i], all[o], SLOTS[s], w, false); if (dist(w, q.at) > .25 || turn(q.yaw, yawOf(all[o], SLOTS[s])) < .1) continue; keepIt(q.name, q.at, q.yaw, all[o].name, fullOf(q.id.c_str()), now); ok = true; } }
    return true;
}
// the bolt key at a part of a section on the hook. 0: it is none; else it was dealt with, and say is what to tell
static int HoistDock(uintptr_t site, int n, int p, int h, int slot, int end, int corner, DWORD now, std::string* say) {
    auto w = inHoist.find(all[p].name); if (w == inHoist.end()) return 0; Hoist& H = hoists[w->second]; if (H.stage == 3 || H.stage == 5 || H.stage == 0) { *say = "One moment: it is still being set down or picked up"; return 1; } size_t k = 0; while (k < H.p.size() && H.p[k].name != all[p].name) k++;
    double t[3]; aim(n, all[p], all[h], SLOTS[slot], t, true); const double high = H.stage == 1 ? HoistHigh(H, k, t, dockYaw(all[p], all[h], SLOTS[slot])) : 0; if (high < .06) return HoistOn(site, n, p, h, slot, end, corner, t, now, say) ? 1 : 0;
    H.dock.on = true; H.dock.part = all[p].name; H.dock.host = all[h].name; H.dock.slot = slot; H.dock.end = end; H.dock.corner = corner; H.dock.since = now; H.dock.said = 0; char b[120]; snprintf(b, sizeof b, "Lined up. Lower the hook %.1f m: it goes on by itself", std::max(.1, high)); *say = b; ml->Log(MOD, "section: %s waits for the hook, %.2f m too high for its place on %s", all[p].name, high, all[h].name); return 1;
}
// it waits for the hook: hands on it lead it over its place, and as soon as the chains let it, it sits. true: it does now
static bool DockTick(uintptr_t site, int n, Hoist& H, DWORD now) {
    auto& D = H.dock; const int p = byName(n, D.part), h = byName(n, D.host); size_t k = 0; while (k < H.p.size() && H.p[k].name != D.part) k++; if (p < 0 || h < 0 || k >= H.p.size() || all[h].moving || nails.count(D.part) || now - D.since > 240000) { D.on = false; return false; }
    double t[3]; aim(n, all[p], all[h], SLOTS[D.slot], t, true); const float yaw = dockYaw(all[p], all[h], SLOTS[D.slot]); const double a = remainder((double)yaw - H.p[k].yaw, 6.283185307179586); rg::V c = { 0, 0, 0 }; for (auto& q : H.p) { const TagDef* d = tagOf(q.id.c_str()); double m[3]; SB_World(q.at, q.yaw, d->mid, m); for (int j = 0; j < 3; j++) c[j] += d->kg * (m[j] - H.p[k].at[j]); }
    double kg = 0; for (auto& q : H.p) kg += tagOf(q.id.c_str())->kg; const double r[3] = { c[0] / kg, c[1] / kg, c[2] / kg }; double to[3]; SB_World(t, (float)a, r, to); const double dx = to[0] - H.w.X[0], dz = to[2] - H.w.X[2], dy = to[1] - H.w.X[1], side = hypot(dx, dz);      // where its middle is to be
    if (side > 3 || fabs(dy) > 3) { D.on = false; ml->Toast("Too far from its place now. Bring it back over it, then bolt again"); return false; }
    const rg::V z = rg::turn(H.w.R, { 0, 0, 1 }), up = rg::turn(H.w.R, { 0, 1, 0 }); const double off_ = remainder(a - atan2(z[0], z[2]), 6.283185307179586), high = HoistHigh(H, k, t, yaw);      // what is left to turn
    if (high < .05 && side < 1.25 && fabs(dy) < .6 && fabs(off_) < .3 && up[1] > .97 && rg::len(H.w.v) < 1) { const int s = D.slot, e = D.end, q = D.corner; std::string say; if (HoistOn(site, n, p, h, s, e, q, t, now, &say)) { ml->Toast("It sits, and it is bolted. The chains can come off"); return true; } D.on = false; return false; }
    auto cap = [](double x, double m) { return std::max(-m, std::min(m, x)); }; H.w.v[0] += cap(2.2 * dx - 2 * H.w.v[0], 1.4) / 60; H.w.v[2] += cap(2.2 * dz - 2 * H.w.v[2], 1.4) / 60; H.w.w[1] += cap(.9 * off_ - 1.8 * H.w.w[1], .5) / 60; return false;
}
static void HoistAgain(Hoist& h, DWORD now) {      // something pulls it off its place: the crane has it again
    h.w.fresh = true; h.w.p.clear(); h.stage = 0; h.began = now; h.w = rg::Whole(); h.top = 0; h.calm = now + 2500; ml->Log(MOD, "together: %s goes up again", h.who.c_str());
                if (h.manual) { bool off = false; for (auto& q : h.p) { auto k = nails.find(q.name); if (k == nails.end()) continue; if (braced(q.name) || h.feet.count(q.name)) nails.erase(k), kept_.erase(q.name), keptNew = off = true; else if (q.name == h.by && k->second.slot != KEEP) { bool own = false; for (auto& o : h.p) own |= o.name == k->second.host; if (!own) nails.erase(k), off = true; } } h.by.clear(); if (off) ml->Toast("The crane took it up again, so the bolts are out. Lower the hook until the chains are slack"); }      // it is on the hook again, and on nothing else
}
// as one, to where it is to stand. Part by part they would get in each other's way. false: it cannot get there
static bool HoistGlide(Hoist& h, DWORD now) {
    rg::V to = { 0, 0, 0 }; for (size_t k = 0; k < h.p.size(); k++) { double c[3]; SB_World(h.p[k].at, h.p[k].yaw, tagOf(h.p[k].id.c_str())->mid, c); to = rg::add(to, { c[0], c[1], c[2] }, h.w.p[k].m / h.w.M); }
    const rg::Q& q0 = h.w.p[0].rq; const double a = remainder(h.p[0].yaw - 2 * atan2(q0[1], q0[3]), 6.283185307179586); const rg::V d = rg::add(to, h.w.X, -1), s = rg::vecOf(rg::qmul({ 0, sin(a / 2), 0, cos(a / 2) }, rg::conj(h.w.R))); const double ld = rg::len(d), ls = rg::len(s);
    if (ld + ls < h.near_ - .003) h.near_ = ld + ls, h.nearer = now; const bool there = (ld < .012 && ls < .012 && h.w.off < .05) || (now - h.nearer > 350 && ld < .6 && ls < .2);      // the ground, or the edge of a plate, is in the way: the rest of it is CZ Site Build's put-down
    double up = 0, under = 0; for (size_t k = 0; k < h.p.size(); k++) { Hung& q = h.p[k]; const auto& b = h.w.p[k]; for (int j = 0; j < 3; j++) q.tug[j] += ((b.pushed ? b.tug[j] : 0) - q.tug[j]) * .1; (q.hook ? up : under) += std::max(0.0, q.tug[1]); }      // the ground pushes at all of them, a chain only where it is hooked
    if (there && up * 60 > .1 * 9.81 * h.w.M && under < .4 * up && now - h.still < 60000) {      // in place, but the chains still pull. It stays there till they hang slack
        h.nearer = now; if (now - h.still > 1500 && !h.said) h.said = now ? now : 1, ml->Toast("In place. Lower the hook a little more, until the chains hang slack"); }
    else if (there) { HoistFree(h); h.stage = 3; h.still = now; h.t = 0; h.near_ = 1e9; h.nearer = now; return true; }
    h.w.led = true; h.w.v = rg::mul(d, std::min(6.0, .8 / std::max(ld, 1e-6))); h.w.w = rg::mul(s, std::min(5.0, .5 / std::max(ls, 1e-6))); return now - h.nearer < 1500;
}
static void HoistTick(uintptr_t site, int n, DWORD now) {
    sectionN = n;
    static uintptr_t last; if (site != last) { last = site; hoists.clear(); inHoist.clear(); heft_.clear(); rest_.clear(); hoistNo.clear(); }
    static unsigned beat; beat++; for (int i = (int)(beat % 16); i < n; i += 16) { if (all[i].moving || !isPanel(all[i].id) || inHoist.count(all[i].name)) continue; Rest& r = rest_[all[i].name]; if (dist(r.c, all[i].at) < 0.003 && turn(r.cy, all[i].yaw) < 0.002) memcpy(r.at, r.c, sizeof r.at), r.yaw = r.cy, r.known = true; memcpy(r.c, all[i].at, sizeof r.c); r.cy = all[i].yaw; }      // still from one look to the next, a quarter of a second
    bool index = false;
    for (size_t g = 0; g < hoists.size();) {
        Hoist& h = hoists[g]; const char* over = NULL; std::vector<BodyRef> B(h.p.size()); int asleep = 0; if (h.w.p.empty()) h.w.p.resize(h.p.size());
        for (size_t k = 0; k < h.p.size() && !over; k++) { Hung& q = h.p[k]; const int i = byName(n, q.name); if (i < 0) { over = "a part is gone"; break; } if (all[i].moving) { over = "a part is in somebody's hands"; break; } if (!hoistOn && !h.manual) { over = "switched off"; break; } auto& r = B[k];
            if (!readBody(q.body, finder.posBytes, finder.motionAt, &r) || !readMotion(&r) || !itself(q, r)) { over = "a body was lost"; break; } if (h.stage == 0) { if (!rouse(site, all[i], &r)) asleep++; } else { if (!awake_(r)) asleep++; if (h.stage != 3) SB_Mine(site, q.machine); else { quiet_.insert(q.name); if (h.t == 4 || (h.t == 40 && dist(all[i].at, q.at) > 0.01)) SB_Put(site, q.machine, q.at, q.yaw); } }
            auto& b = h.w.p[k]; b.s = q.heft; b.x = { r.pos[0], r.pos[1], r.pos[2] }; b.q = { r.q[0], r.q[1], r.q[2], r.q[3] }; b.v = { r.m.v[0], r.m.v[1], r.m.v[2] }; b.w = { r.m.w[0], r.m.w[1], r.m.w[2] }; }
        if (!over && h.stage == 0) {
            if (asleep) { if (now - h.began > 1500) over = "some parts would not wake up"; else { for (auto& r : B) if (awake_(r)) { const float V[3] = { 0, (float)(9.81 / 60 - .06), 0 }, Z[3] = { 0, 0, 0 }; wr(r.motion, V, 12); wr(r.motion + 16, Z, 12); } g++; continue; } }
            else { // all awake: joined at the places they had
                for (size_t k = 0; k < h.p.size(); k++) { auto& b = h.w.p[k]; const auto& m = B[k].m; const TagDef* t = tagOf(h.p[k].id.c_str()); double c[3]; SB_World(h.p[k].at, h.p[k].yaw, t->mid, c); b.m = 1 / (double)m.perKg; for (int j = 0; j < 3; j++) b.Id[j] = m.inv[j] > 1e-12 ? 1.0 / m.inv[j] : 1e9; b.If = { m.frame[0], m.frame[1], m.frame[2], m.frame[3] }; b.x = { c[0], c[1], c[2] }; b.q = { 0, sin(h.p[k].yaw / 2.0), 0, cos(h.p[k].yaw / 2.0) }; }
                h.w.Join(); for (size_t k = 0; k < h.p.size(); k++) { auto& b = h.w.p[k]; b.x = { B[k].pos[0], B[k].pos[1], B[k].pos[2] }; b.q = { B[k].q[0], B[k].q[1], B[k].q[2], B[k].q[3] }; } h.stage = 1; h.still = now; }
        }
        if (!over && h.stage == 3) {      // held where it was set down: given back what gravity takes, and a little toward its place, as one that was just bolted
            h.t++; double most = 0; for (size_t k = 0; k < h.p.size(); k++) { const Hung& q = h.p[k]; const auto& b = h.w.p[k]; const TagDef* t = tagOf(q.id.c_str()); double c[3]; SB_World(q.at, q.yaw, t->mid, c); const rg::V d = rg::add({ c[0], c[1], c[2] }, b.x, -1), s = rg::vecOf(rg::qmul({ 0, sin(q.yaw / 2.0), 0, cos(q.yaw / 2.0) }, rg::conj(b.q))); most = std::max(most, std::max(rg::len(d), rg::len(s)));
                if (!awake_(B[k])) continue; auto cap = [](double x, double m) { return (float)std::max(-m, std::min(m, x)); }; const float V[3] = { cap(5 * d[0], .6), cap(5 * d[1], .6) + (float)(9.81 / 60), cap(5 * d[2], .6) }, W[3] = { cap(5 * s[0], .5), cap(5 * s[1], .5), cap(5 * s[2], .5) }; wr(B[k].motion, V, 12); wr(B[k].motion + 16, W, 12); }
            if (most < h.near_ - .003) h.near_ = most, h.nearer = now;
            if (most > 0.12 && now - h.still > 1100 && now - h.nearer > 700) { HoistAgain(h, now); g++; continue; }      // the crane takes it again
            if (now - h.still > 2000 && most < .12 && (asleep == (int)h.p.size() || (h.near_ < .02 && now - h.nearer > 900) || now - h.still > 6000)) { HoistFree(h); HoistDone(h, now); hoists.erase(hoists.begin() + g); hoistIndex(); continue; }
            g++; continue; }
        if (!over && h.stage == 2) { if (!asleep || asleep < (int)h.p.size()) { double most = 0; for (auto& b : h.w.p) most = std::max(most, rg::len(b.v)); if (most > 0.08) { rg::V P{}; for (auto& b : h.w.p) P = rg::add(P, b.v, b.m); h.w.v = rg::mul(P, 1 / h.w.M); h.w.w = { 0, 0, 0 }; h.w.fresh = true; h.stage = 1; h.still = now; } } if (h.stage == 2) { g++; continue; } }
        if (!over) {
            h.w.led = false; if (h.stage == 5) { if (!HoistGlide(h, now)) { HoistAgain(h, now); g++; continue; } if (h.stage == 3) { g++; continue; } }
            h.w.most = now - h.began < 100 || (int)(h.calm - now) > 0 ? 1.2 : 0; h.w.Step(1 / 60.0, 9.81); if (h.stage == 1 && h.dock.on && DockTick(site, n, h, now)) { g++; continue; } if (h.w.off > 2.5 || rg::len(h.w.v) > 60) over = "it came apart";
            else {
                // a tag line at one of its ends: the pull goes to all of it
                for (auto& l : tagLines) for (auto& q : h.p) if (q.name == l.second.piece) { const int i = byName(n, q.name); const TagDef* t = tagOf(q.id.c_str()); double e[3]; eyeAt(all[i], t, l.second.eye, e); const double dx = l.second.hand[0] - e[0], dz = l.second.hand[2] - e[2], d = hypot(dx, dz); if (d > 0.3 && d > l.second.len) { const double nx = dx / d, nz = dz / d, rx = e[0] - h.w.X[0], rz = e[2] - h.w.X[2], arm = rz * nx - rx * nz, I = std::max(1.0, h.w.I0[4]), goes = (h.w.v[0] + h.w.w[1] * rz) * nx + (h.w.v[2] - h.w.w[1] * rx) * nz, per = 1 / h.w.M + arm * arm / I, F = std::min(std::min(14000.0, 0.09 * h.w.M * 9.81), std::max(0.0, (std::min(1.4, 1.6 * (d - l.second.len)) - goes) / per / 0.35)) / 60; const rg::V dv = { F * nx / h.w.M, 0, F * nz / h.w.M }; const double dw = arm * F / I; h.w.v = rg::add(h.w.v, dv); h.w.w[1] += dw; for (auto& b : h.w.p) { const rg::V a = rg::turn(h.w.R, b.rx), x = rg::add(dv, rg::cross({ 0, dw, 0 }, a)); b.V_ = b.cv = rg::add(b.V_, x); b.W_[1] += dw; b.cw = b.W_; } } for (auto& b : h.w.p) (void)b; h.w.w[1] *= exp(-0.9 / 60); }
                bool ok = true; for (size_t k = 0; k < h.p.size(); k++) { const auto& b = h.w.p[k]; for (int j = 0; j < 3; j++) ok &= std::isfinite(b.V_[j]) && std::isfinite(b.W_[j]) && fabs(b.V_[j]) < 80 && fabs(b.W_[j]) < 40; } if (!ok) over = "its speed made no sense";
                else for (size_t k = 0; k < h.p.size(); k++) { const auto& b = h.w.p[k]; if (!awake_(B[k])) continue; const float V[3] = { (float)b.V_[0], (float)b.V_[1], (float)b.V_[2] }, W[3] = { (float)b.W_[0], (float)b.W_[1], (float)b.W_[2] }; wr(B[k].motion, V, 12); wr(B[k].motion + 16, W, 12); sleepy(h.p[k], B[k].motion, false); }
                if (!over && h.stage == 1) Hefts(h, B);
                h.top = std::max(h.top, h.w.off); if (!(rg::len(h.w.v) < 0.03 && rg::len(h.w.w) < 0.02 && h.w.held)) h.still = now;
                if (!over && !h.manual && h.stage == 1 && now - h.still > 1200) {      // it stands on something and is still: upright, it is set down for good; leaning, it is left as it lies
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
