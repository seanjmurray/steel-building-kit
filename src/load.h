// Loadout bins and the bulk boxes they fill, and the shift board. A bin keeps its materials apart, gives them off one after the other and fills the box that stands still under
// it, up to the load that was set. The box gives it off again at a tip, a feed, a fuel bunker, a sales silo or a plant.
static const double BOOM_KEEPS = 15;                            // m3 a stacker takes in before it stops to wait for a truck
static double binMost(const std::string& n) { for (auto& s : stand) if (s.name == n) if (const Mouth* q = mouthOf(s.id)) return q->most; return 80; }
static bool binTakes(const std::string&, const std::string& m) { return !m.empty(); }
static bool waits(const std::string& stacker);
static bool binRoom(const std::string& n) { auto b = bins.find(n); if (b != bins.end() && waits(n)) return allOf(b->second) < BOOM_KEEPS; return b == bins.end() || allOf(b->second) < binMost(n) - 3; }
static void GiveBin(const std::string& n, const std::string& m, double m3) { Bin& b = bins[n]; if (b.m3 < 0.05 && b.what != m) { if (b.m3 > 0) b.rest[b.what] += b.m3; b.what = m; b.m3 = 0; auto r = b.rest.find(m); if (r != b.rest.end()) b.m3 = r->second, b.rest.erase(r); } if (b.what == m) b.m3 += m3; else b.rest[m] += m3; Works(n); }
static void Turn(Bin& b, const std::string& m) { auto r = b.rest.find(m); if (r == b.rest.end() || m == b.what) return; const double v = r->second; b.rest.erase(r); if (b.m3 > 0.005) b.rest[b.what] += b.m3; b.what = m; b.m3 = v; }      // to another of its materials
static bool hasGate(const std::string& bin, const std::string& m) { for (auto& q : gates) if (q.second.bin == bin && (m == q.second.mat || (isIron(m) && isIron(q.second.mat)))) return true; return false; }
static bool canGate(const std::string& bin, const std::string& m);      // it has a gate for that, or can borrow one
static void NextUp(const std::string& n, Bin& b, bool gatesOnly) {      // while nothing stands under it: what comes next. What it has begun with, as long as there is some; then the most, first of what has a gate
    const bool g = hasGate(n, b.what); if (b.m3 > 1 && (g || b.rest.empty())) return; std::string best; double most = 0; for (auto& r : b.rest) { if (r.second <= 1 || (gatesOnly && !canGate(n, r.first))) continue; const double v = r.second + (hasGate(n, r.first) ? 1000 : 0); if (v > most) most = v, best = r.first; }
    if (!best.empty() && most > (b.m3 > 1 ? b.m3 + (g ? 1000 : 0) : 0)) Turn(b, best);
}
static std::string alsoIn(const Bin& b) { std::string o; char c[64]; for (auto& r : b.rest) if (r.second >= 0.5) { snprintf(c, sizeof c, "%s%.0f t %.20s", o.empty() ? "" : ", ", r.second * weightOf(r.first), r.first.c_str()); if (o.size() + strlen(c) > 40) break; o += c; } return o; }
static void Moved_(double m3) { shiftM3 += m3; }
static int heapOf(const std::string& m) { return m.find("ore") != std::string::npos || isIron(m) || m == "clay" ? 0 : classOf(m) == M_STONE ? 1 : classOf(m) == M_ORE ? 0 : 2; }      // which of the heaps in the model has its colour
// kept as name@x.z:material~m3
static void KeepBulk() {
    std::vector<std::string> keep; std::map<std::string, std::string> mine;
    auto one = [&](const std::string& n, const double* at, const std::string& m, double m3) { char b[96]; if (m3 >= 0.05 && !m.empty()) snprintf(b, sizeof b, "@%d.%d:%.40s~%.2f", (int)lround(at[0]), (int)lround(at[2]), m.c_str(), m3), mine[n] = n + b; else mine[n] = ""; };
    for (auto& b : bulks) one(b.first, b.second.at, b.second.what, b.second.m3); for (auto& s : stand) { auto b = bins.find(s.name); if (b != bins.end()) { one(s.name, s.at, b->second.what, b->second.m3); for (auto& r : b->second.rest) { char c[64]; snprintf(c, sizeof c, "~%.40s~%.2f", r.first.c_str(), r.second); std::string& q = mine[s.name]; if (r.second >= 0.05) { if (q.empty()) one(s.name, s.at, r.first, r.second); else if (q.size() < 300) q += c; } } } }
    if (mine.empty()) return; static std::map<std::string, std::array<int, 2>> had; const std::string s = LongGet(ml, MOD, "bulk") + ",";
    for (size_t a = 0, c; (c = s.find(',', a)) != std::string::npos; a = c + 1) { std::string n, p; int x, z; if (!OneDev(s.substr(a, c - a), &n, &x, &z, &p)) continue; if (mine.count(n)) { auto h = had.find(n); if (h != had.end() && abs(h->second[0] - x) < 3 && abs(h->second[1] - z) < 3) continue; const std::string& q = mine[n]; int x2, z2; std::string n2, p2; if (OneDev(q, &n2, &x2, &z2, &p2) && hypot(x - x2, z - z2) < 40) continue; } keep.push_back(s.substr(a, c - a)); }
    for (auto& q : mine) { std::string n, p; int x, z; if (OneDev(q.second, &n, &x, &z, &p)) keep.push_back(q.second), had[q.first] = { x, z }; }
    size_t from = keep.size(), len = 0; while (from > 0 && len + keep[from - 1].size() + 1 < 12000) len += keep[--from].size() + 1;
    std::string o; for (size_t k = from; k < keep.size(); k++) o += (o.empty() ? "" : ",") + keep[k]; if (o.empty()) o = "none"; static std::string said = "?"; if (o != said) { said = o; LongSet(ml, MOD, "bulk", o); }
}
static bool RecallBulk(const std::string& name, const double* at, std::string* what, double* m3, std::map<std::string, double>* rest = 0) {
    const std::string s = LongGet(ml, MOD, "bulk") + ","; double best = 40; bool any = false; for (size_t a = 0, c; (c = s.find(',', a)) != std::string::npos; a = c + 1) { std::string n, p; int x, z; if (!OneDev(s.substr(a, c - a), &n, &x, &z, &p) || n != name) continue; const double d = hypot(x - at[0], z - at[2]); const size_t w = p.find('~'); if (d > best || w == std::string::npos) continue; const double v = atof(p.c_str() + w + 1); if (!(v > 0 && v <= 400)) continue; best = d; *what = p.substr(0, w); *m3 = v; any = true; if (rest) { rest->clear(); const auto f = Fields(p, 14); for (size_t k = 2; k + 1 < f.size(); k += 2) { const double r = atof(f[k + 1].c_str()); if (!f[k].empty() && r > 0 && r <= 400 && f[k] != *what) (*rest)[f[k]] = r; } } }
    return any;
}
static bool gated(const std::string& bin) { for (auto& q : gates) if (q.second.bin == bin) return true; return false; }
static bool truckAt(const std::string& bin) { AcquireSRWLockShared(&scaleLock); auto p = pours.find(bin); const bool t = p != pours.end() && (p->second.open || p->second.shut > 0 || (p->second.last >= 0 && p->second.silent < 5)); ReleaseSRWLockShared(&scaleLock); return t; }
static std::map<std::string, std::string> homeOf;              // gates lent to a bin that has a truck and no gate for its load: the bin they go back to
// what a large stacker does, set on its card: 1 fills a truck under its boom and heaps when there is none, 2 only trucks and stands still between them, 3 only heaps.
// Never set: 2 when it has a small gate cabinet of its own, as it was before there was a choice, else 1
static int boomMode(const std::string& n) { auto d = dev.find(n); const size_t c = d == dev.end() ? std::string::npos : d->second.find('~'); const int m = c == std::string::npos ? 0 : atoi(d->second.c_str() + c + 1); if (m >= 1 && m <= 3) return m; for (auto& q : gates) if (q.second.bin == n && !homeOf.count(q.first) && q.first.find("stl_ch_") != std::string::npos) return 2; return 1; }
static bool isBoom(const std::string& n) { for (auto& s : stand) if (s.name == n) return !strcmp(s.id, "stl_stkb"); return false; }
static bool fillsTrucks(const std::string& stacker) { const int m = boomMode(stacker); return m == 2 || (m == 1 && truckAt(stacker)); }
static bool waits(const std::string& n) { return isBoom(n) && !truckAt(n); }      // it keeps its load for a truck that is not there
static int idleGate(const Stand& s, const Mouth& q, const char* mat) {      // the nearest cabinet for that whose bin has no truck, within 90 m
    const double p[3] = { 0, 0, q.z }; double w[3], best = 90; SB_World(s.at, s.yaw, p, w); int o = -1;
    for (int i = 0; i < placedN; i++) { auto g = gates.find(all[i].name); if (g == gates.end() || all[i].moving || g->second.mat != mat || g->second.bin.empty() || truckAt(g->second.bin)) continue; const bool big = bigGate(all[i].id); if (q.big != 2 && q.big != (int)big) continue; const double d = flat(w, all[i].at) + (big ? 0 : 20); if (d < best) best = d, o = i; }
    return o; }
static const Mat* gateMat(const std::string& what) { for (auto& t : MATS) if (what == t.id || (isIron(what) && isIron(t.id))) return &t; return 0; }
static std::set<std::string> lendable;                         // bin/material, for bins with a truck: found by Lend(), since Pours() asks while it holds the lock truckAt() needs
static bool canGate(const std::string& bin, const std::string& m) { if (hasGate(bin, m)) return true; const Mat* t = gateMat(m); return t && lendable.count(bin + "/" + t->id); }
// what a stacker pours next into the truck under it: what it has most of, so that a rest of something else never holds it up
static void NextPour(const std::string& n, Bin& b) { std::string best; double most = b.m3 >= 4 && canGate(n, b.what) ? 1e9 : canGate(n, b.what) ? b.m3 : 0; for (auto& r : b.rest) if (r.second > most + 0.01 && canGate(n, r.first)) most = r.second, best = r.first; if (!best.empty()) Turn(b, best); }
static int lentTries; static std::string lentWas;             // kept as gate=bin@x.z; read while the site's pieces come in
static void LentRecall(int n) {
    if (lentTries >= 15) return; lentTries++; const std::string s = LongGet(ml, MOD, "gates_lent"); size_t a = 0;
    while (a < s.size()) { size_t b = s.find(',', a); if (b == std::string::npos) b = s.size(); const std::string t = s.substr(a, b - a); a = b + 1; const size_t c = t.find('='), e = t.rfind('@'); int x, z; if (c == std::string::npos || e == std::string::npos || e < c || sscanf(t.c_str() + e + 1, "%d.%d", &x, &z) != 2) continue;
        const std::string g = t.substr(0, c), h = t.substr(c + 1, e - c - 1); auto q = gates.find(g); if (homeOf.count(g) || q == gates.end() || q->second.bin == h) continue; for (int i = 0; i < n; i++) if (h == all[i].name && hypot(all[i].at[0] - x, all[i].at[2] - z) < 2) homeOf[g] = h; } }
static void LentKeep(int n) {
    if (lentTries < 15) return; std::string o; char b[40]; for (auto& q : homeOf) for (int i = 0; i < n; i++) if (q.second == all[i].name) { snprintf(b, sizeof b, "@%d.%d", (int)lround(all[i].at[0]), (int)lround(all[i].at[2])); o += (o.empty() ? "" : ",") + q.first + "=" + q.second + b; break; }
    if (o == lentWas) return; lentWas = o; LongSet(ml, MOD, "gates_lent", o.empty() ? "none" : o); }
static void Lend(int n) {
    LentRecall(n); lendable.clear(); for (auto& s : stand) if (const Mouth* q = mouthOf(s.id)) if (bins.count(s.name) && truckAt(s.name)) for (auto& t : MATS) if (idleGate(s, *q, t.id) >= 0) lendable.insert(s.name + "/" + t.id);
    for (auto it = homeOf.begin(); it != homeOf.end();) { bool there = false; for (int i = 0; i < n; i++) there |= it->first == all[i].name && !all[i].moving; auto g = gates.find(it->first); if (!there || g == gates.end()) { it = homeOf.erase(it); continue; }      // picked up by hand: it is where you put it
        const std::string now_ = g->second.bin; bool home = false; for (auto& s : stand) home |= s.name == it->second; if (now_ == it->second || !home) { it = homeOf.erase(it); continue; } if (!truckAt(now_)) g->second.bin = it->second; ++it; }
    for (auto& s : stand) if (const Mouth* q = mouthOf(s.id)) { auto b = bins.find(s.name); if (b == bins.end() || b->second.what.empty() || b->second.m3 < 0.05 || !truckAt(s.name)) continue; const Mat* m = 0; for (auto& t : MATS) if (b->second.what == t.id || (isIron(b->second.what) && isIron(t.id))) m = &t; if (!m) continue;
        bool own = false; for (auto& g : gates) own |= g.second.bin == s.name && g.second.mat == m->id; if (own) continue; const int take_ = idleGate(s, *q, m->id);
        if (take_ >= 0) { Gate& g = gates[all[take_].name]; if (!homeOf.count(all[take_].name)) homeOf[all[take_].name] = g.bin; ml->Log(MOD, "%s goes to %s for a truck", all[take_].name, s.name.c_str()); g.bin = s.name; } }
    LentKeep(n);
}
static void Gates(int n) { placedN = n;                        // once a second, in every game: which cabinet belongs to which bin: the nearest mouth
    gates.clear(); for (int i = 0; i < n; i++) if (!all[i].moving) if (const Mat* m = matOf(all[i].id)) { const bool big = bigGate(all[i].id); double best = big ? GATE_REACH + 6 : GATE_REACH; std::string at; for (auto& s : stand) if (const Mouth* q = mouthOf(s.id)) { if (q->big != 2 && q->big != (int)big) continue; const double p[3] = { 0, 0, q->z }; double w[3]; SB_World(s.at, s.yaw, p, w); const double d = flat(w, all[i].at); if (d < best && fabs(s.at[1] + q->ground - all[i].at[1]) < 5) best = d, at = s.name; } gates[all[i].name] = Gate{ at, m->id }; }
    if (isHost && !shared) Lend(n);
}
static const Stand* binHost(const std::string& legs) { const Stand* s = onHost("stl_lo", legs); return s ? s : onHost("stl_lo2", legs); }
static void Bulk(int n, double sec) {                          // once a second, on the host
    std::map<std::string, bool> hereB, hereK; char b[96];
    for (int i = 0; i < n; i++) if (!strcmp(all[i].id, "stl_bbox")) {
        const std::string name = all[i].name; hereB[name] = true; auto q = bulks.find(name); if (q == bulks.end()) { Bulk_ k; k.m3 = 0; k.still = 0; k.under = false; memcpy(k.at, all[i].at, sizeof k.at); RecallBulk(name, all[i].at, &k.what, &k.m3); k.m3 = std::min(k.m3, BULK_M3); q = bulks.insert({ name, k }).first; }
        Bulk_& k = q->second; const double d = hypot(hypot(k.at[0] - all[i].at[0], k.at[2] - all[i].at[2]), k.at[1] - all[i].at[1]); k.still = all[i].moving || d > 0.12 ? 0 : k.still + 1; memcpy(k.at, all[i].at, sizeof k.at); k.under = false;
    }
    for (auto it = bulks.begin(); it != bulks.end();) if (hereB.count(it->first)) ++it; else it = bulks.erase(it);
    for (auto& s : stand) {
        const bool lo = loLegs(s.id), sb = !strcmp(s.id, "stl_bin"), sk = !strcmp(s.id, "stl_stkb") && fillsTrucks(s.name); if (!lo && !sb && !sk) continue; hereK[s.name] = true;
        if (!bins.count(s.name)) { Bin k; k.m3 = k.t = k.had = 0; k.st = 0; double v = 0; if (RecallBulk(s.name, s.at, &k.what, &v, &k.rest)) k.m3 = std::min(v, binMost(s.name)); if (sk) { static std::set<std::string> had_; if (boomMode(s.name) != 2 && !had_.insert(s.name).second) k = Bin(), k.m3 = k.t = k.had = 0, k.st = 0; } bins[s.name] = k; if (sk) { auto& d = due[s.name]; for (auto& g : d) if (g.second > 0.01) GiveBin(s.name, g.first, g.second); d.clear(); } }
        Bin& k = bins[s.name]; const bool up = sb || sk || binHost(s.name), on = sb || runs_(s.name); const double goal = goalOf(s.name); { AcquireSRWLockShared(&scaleLock); auto p = pours.find(s.name); const bool truck = p != pours.end() && (p->second.last >= 0 || p->second.open || p->second.shut > 0); ReleaseSRWLockShared(&scaleLock); if (!truck && k.box.empty()) NextUp(s.name, k, false); }
        for (auto r = k.rest.begin(); r != k.rest.end();) if (r->second < 0.01) r = k.rest.erase(r); else ++r;
        std::string box; double best = 1e9; for (auto& q : bulks) { double l[3]; Local(s.at, s.yaw, q.second.at, l); const double y = sb ? l[1] + 6.3 : l[1]; if (sk) l[2] -= 14.7; if (fabs(l[0]) < 1.5 && fabs(l[2]) < 2.2 && y > -0.6 && y < 3.4 && hypot(l[0], l[2]) < best) best = hypot(l[0], l[2]), box = q.first; }
        if (box != k.box) {                                    // that one drove off: only now is it a load
            auto o = bulks.find(k.box); if (o != bulks.end() && o->second.m3 - k.had > 0.2) { const double t = (o->second.m3 - k.had) * weightOf(o->second.what); shiftLoads++; shiftTonnes += t; ApiEvent("box_loaded", s.name, o->second.what, t); ml->Log(MOD, "%s: a box took %.1f t of %s", s.name.c_str(), t, o->second.what.c_str()); }
            k.box = box; k.had = box.empty() ? 0 : bulks[box].m3; }
        if (!box.empty()) { Bulk_& q = bulks[box]; if (q.m3 >= 0.05) Turn(k, q.what); else if (k.m3 < 0.05) NextUp(s.name, k, false); }      // on with what is in the box
        const double w = weightOf(k.what); k.st = 0; k.t = 0; const char* nm = k.what.c_str();
        if (!up) { k.say = "Needs its bin on top"; continue; } if (!on) { k.say = noPower(s.name); if (box.empty()) continue; }
        if (box.empty()) { if (k.m3 < 0.05) k.say = sk ? "Waits for a truck under its boom" : "Empty. Lead a conveyor to it"; else { const std::string a = alsoIn(k); snprintf(b, sizeof b, a.empty() ? "%.0f of %.0f m3, %.24s. Set a bulk box under it" : "%.0f of %.0f m3: %.24s, then %s", allOf(k), binMost(s.name), nm, a.c_str()); k.say = b; } continue; }
        Bulk_& q = bulks[box]; q.under = true; k.t = q.m3 * weightOf(q.what.empty() ? k.what : q.what);
        if (!on) { k.st = 3; continue; }
        if (q.m3 >= 0.05 && k.m3 >= 0.05 && q.what != k.what) { k.st = 3; snprintf(b, sizeof b, "The box holds %.24s, the bin %.24s", q.what.c_str(), nm); k.say = b; continue; }
        const double full = goal > 0 ? std::min(BULK_M3, goal / weightOf(q.m3 >= 0.05 ? q.what : k.what)) : BULK_M3;
        if (q.m3 >= full - 0.01) { k.st = 2; snprintf(b, sizeof b, "Loaded: %.1f t of %.30s. Drive on", k.t, q.what.c_str()); k.say = b; continue; }
        if (k.m3 < 0.05) { k.st = 1; k.say = "The bin is empty: waiting for the conveyor"; continue; }
        k.st = 1; if (q.still >= 2) { const double d = std::min(std::min(BIN_FILL * sec, full - q.m3), k.m3); if (q.m3 < 0.05) q.what = k.what; q.m3 += d; k.m3 -= d; k.t = q.m3 * w; if (d > 0) Works(s.name), gives[s.name] = GetTickCount(); if (q.m3 >= full - 0.01) k.st = 2; }
        snprintf(b, sizeof b, k.st == 2 ? "Loaded: %.1f t of %.30s. Drive on" : "Filling: %.1f t of %.30s", k.t, nm); k.say = b;
    }
    for (auto it = bins.begin(); it != bins.end();) if (hereK.count(it->first)) ++it; else { for (auto& s : stand) if (s.name == it->first && !strcmp(s.id, "stl_stkb")) { auto& d = due[s.name]; if (it->second.m3 > 0.01) d[it->second.what] += it->second.m3; for (auto& g : it->second.rest) d[g.first] += g.second; } it = bins.erase(it); }      // a stacker without a truck heaps what it kept
    // boxes that stand still beside a silo or a plant empty into it. Those between the walls of a tip or a feed: Unload(), from Dig()
    for (auto& f : bulks) { Bulk_& q = f.second; if (q.still < 3 || q.under || q.m3 < 0.005) { if (q.m3 < 0.005) q.m3 = 0; continue; }
        for (auto& r : ran) { const bool silo = r.kind == 6, plant = r.kind == 8 || r.kind == 9; if ((!silo && !plant) || flat(r.at, q.at) > (silo ? 7.5 : 9.5)) continue; double d = std::min(q.m3, BULK_OUT * sec);
            if (silo) { d = std::min(d, std::max(0.0, SILO_M3 - siloM3(r.name))); silos[r.name].in[q.what] += d; } else { if (!plantTakes(r.kind, q.what)) continue; const double room = plantRoom(r.kind, r.name); if (room <= 1) d = 0; if (d > 0) GivePlant(r.kind, r.name, d); }
            q.m3 -= d; break; } }
}
static double Unload(const double* at, float yaw, bool big, double sec, const std::function<bool(const std::string&)>& goes, std::string* what) {      // out of a box between the walls there
    const double g = big ? 1.5 : 1; for (auto& f : bulks) { Bulk_& q = f.second; if (q.still < 3 || q.under || q.m3 <= 0) continue; double l[3]; Local(at, yaw, q.at, l); if (fabs(l[0]) > 6 * g || l[2] < -5 * g || l[2] > 9 * g || l[1] < -1 || l[1] > 4 || !goes(q.what)) continue; const double d = std::min(q.m3, BULK_OUT * sec); q.m3 -= d; *what = q.what; return d; }
    return 0;
}
// ---- trucks. CZ's code (loads.toml) pours one material for each gate cabinet into the bed under its chute. This turns the cabinets: the one
// for what is in the bin toward the bin when a truck stands there, and away again when it has its load, so CZ's chute points at nothing.
// CZ takes a price; what came out of our bin is paid back. How much it was, a script of the bin's measures in the bed
static void Poured(double x, double z, double m3, double bed = 0) {
    AcquireSRWLockExclusive(&scaleLock); for (auto& f : pours) { Pour& p = f.second; if (hypot(p.at[0] - x, p.at[2] - z) > 0.5 || !std::isfinite(m3)) continue; p.silent = 0; if (std::isfinite(bed) && m3 >= 0) p.bed = bed; if (m3 < -1.5) { p.state = 4; break; } if (p.state == 4) p.state = 0;
        if (m3 < 0) { if (p.last >= 0 && p.last - p.start > 0.3) p.left = p.last - p.start; p.last = -1; p.seen = 0; break; }      // it drove off, or there was none
        m3 = std::min(m3, 500.0); if (p.last < 0) { p.start = p.peak = p.last = m3; p.seen = 1; break; } p.seen++; const double d = m3 - p.peak; if (d > 0) { if (d < p.fast) p.stock += d; else p.start += d; p.peak = m3; } else if (d < -0.5) p.start = std::max(0.0, p.start + d), p.peak = m3; p.last = m3; break; }      // more at once than it can pour: a loader did that
    ReleaseSRWLockExclusive(&scaleLock);
}
static int LuaPour(void* L) { const MLLuau* l = ml->luau; const double x = l->checknumber(L, 1), z = l->checknumber(L, 2), v = l->checknumber(L, 3), y = l->checknumber(L, 4); Poured(x, z, v, y); return 0; }
static bool turnedTo(const Stand& s, const Mouth& q, int i, bool on, uintptr_t site) {      // a cabinet to its place in the row, turned to the bin or away
    int k = 0; while (k < 6 && strcmp(MATS[k].post + 7, all[i].id + 7)) k++; const bool wide = bigGate(all[i].id); const bool boom = !strcmp(s.id, "stl_stkb"); const double out = wide ? 8.6 : q.side, row = (wide ? 1.3 : q.step) * (k - 2.5); const double p[3] = { boom ? row : out, q.ground + 0.02, boom ? q.z - out : q.z + row }; double w[3]; SB_World(s.at, s.yaw, p, w); const float yaw = (float)(s.yaw + (boom ? PI / 2 : 0) + (on ? 0 : PI));      // under a boom they stand back toward the stacker: the trucks cross there, or drive over a scale
    w[1] = boom && all[i].at[1] < w[1] + 1.5 && all[i].at[1] > w[1] - 9 ? all[i].at[1] : all[i].at[1] > w[1] - 1.5 && all[i].at[1] < w[1] + 1.5 && flat(w, all[i].at) < 0.2 ? all[i].at[1] : w[1];
    if (flat(w, all[i].at) < 0.2 && turn(all[i].yaw, yaw) < 0.1) return true; static std::map<std::string, DWORD> tried; const DWORD now = GetTickCount(); auto t = tried.find(all[i].name); if (t != tried.end() && now - t->second < 1500) return false; if (tried.size() > 500) tried.clear(); tried[all[i].name] = now; SB_Put(site, all[i].machine, w, yaw); return false;
}
static void ShutInTime(uintptr_t site) {                       // every tick: a second is 2 m3
    std::string cab; AcquireSRWLockExclusive(&scaleLock); for (auto& f : pours) { Pour& p = f.second; if (p.open && p.last >= p.most - p.cut) { cab = p.cab; ml->Log(MOD, "%s: gate shut in time at %.2f m3 in the bed", f.first.c_str(), p.last); p.open = false; p.done = p.dry != 1; p.ran = p.dry == 2; p.shut = std::max(0.001, p.last); p.still = 0; break; } } ReleaseSRWLockExclusive(&scaleLock);
    if (cab.empty()) return; int n = SB_AllPlaced(site, all, 2048); if (n > 2048) n = 2048; placedN = std::max(0, n); for (int i = 0; i < n; i++) if (cab == all[i].name && !all[i].moving) { double at[3] = { all[i].at[0], all[i].at[1], all[i].at[2] }; SB_Put(site, all[i].machine, at, (float)(all[i].yaw + PI)); return; }
}
static void Pours(uintptr_t site, int n) {                     // once a second, on the host
    std::vector<int> gi; for (int i = 0; i < n; i++) if (gates.count(all[i].name)) gi.push_back(i);      // the gates among the pieces, looked up once
    AcquireSRWLockExclusive(&scaleLock); std::map<std::string, bool> here; char b[96];
    for (auto& s : stand) if (const Mouth* q = mouthOf(s.id)) {
        const bool boom = !strcmp(s.id, "stl_stkb"); auto kb = bins.find(s.name); if (kb == bins.end() && !boom) continue; here[s.name] = true; if (!pours.count(s.name)) { Pour f = {}; f.last = -1; f.lead = q->big == 1 ? 4 : 1; f.fast = q->big == 1 ? 12 : 4; f.wide = q->big == 1; pours[s.name] = f; } Pour& p = pours[s.name]; memcpy(p.at, s.at, sizeof p.at); p.silent++; if (kb == bins.end()) { p.open = p.done = p.ran = false; p.shut = p.stock = p.left = 0; p.owed.clear(); for (int i : gi) { auto c = gates.find(all[i].name); if (c != gates.end() && c->second.bin == s.name && !all[i].moving) turnedTo(s, *q, i, false, site); } continue; } Bin& k = kb->second; if (p.last >= 0 && p.bed > 0) dropTo[s.name] = p.bed;
        if (boom) { if (p.last >= 0 && !p.open && p.shut <= 0) NextPour(s.name, k); } else if (p.last >= 0 && !p.open && !p.done && p.shut <= 0 && p.last - p.start < 0.3) NextUp(s.name, k, true);      // a truck, and nothing poured yet
        const Mat* m = 0; for (auto& t : MATS) if (k.what == t.id || (isIron(k.what) && isIron(t.id))) m = &t; const bool on = runs_(s.name) || !strcmp(s.id, "stl_bin"), up = !loLegs(s.id) || binHost(s.name); int cab = -1; for (int i : gi) { auto c = gates.find(all[i].name); if (c != gates.end() && c->second.bin == s.name && !all[i].moving && m && c->second.mat == m->id) { if (cab < 0 || bigGate(all[i].id)) cab = i; } } if (cab >= 0 && !p.open && p.shut <= 0 && p.wide != bigGate(all[cab].id)) p.wide = !p.wide, p.lead = p.wide ? 4 : 1, p.fast = p.wide ? 12 : 4;
        if (p.left > 0) { const double t = p.left * (m ? m->t : 1.6); shiftLoads++; shiftTonnes += t; ApiEvent("truck_loaded", s.name, m ? m->id : k.what, t); ml->Log(MOD, "%s: loaded a truck with %.1f t", s.name.c_str(), t); } p.left = 0;
        const double got = p.stock, own = m && (p.open || p.shut > 0) ? std::min(got, k.m3) : 0; p.stock = 0; p.still = got > 0.02 ? 0 : p.still + 1;
        if (own > 0) { k.m3 -= own; Works(s.name); } double& owe = p.owed[k.what]; if (p.open || p.shut > 0) owe = std::min(20.0, owe + got - own); if (owe > 0) { const double back = std::min(owe, k.m3); owe -= back; k.m3 -= back; } if (got > 0.02 && (p.open || p.shut > 0)) gives[s.name] = GetTickCount();      // what fell after it was empty comes off what arrives next
        p.calm = k.m3 > p.held + 0.01 ? 0 : p.calm + 1; p.held = k.m3;
        if (got > 0 && m && (p.open || p.shut > 0)) if (double* a = Account(site)) *a += got * m->t * m->usd;      // all of it: the gate is only open while the bin has some
        const double goal = goalOf(s.name), most = goal > 0 && m ? goal / m->t : 1e9; p.dry = p.last >= 0 && p.last + k.m3 < most ? k.rest.empty() || boom ? 1 : 2 : 0; p.most = p.dry ? p.last + k.m3 : most; if (!p.open || !p.dry) p.cut = p.dry ? std::min(p.lead, 0.4 * k.m3) : p.lead; const bool truck = p.last >= 0 && p.silent < 5, able = m && up && on && cab >= 0 && p.state != 4;
        if (!truck) { p.open = p.done = p.ran = false; p.shut = 0; if (p.state != 4) p.state = 0; }
        else {
            if (p.shut > 0 && p.still >= 3) { const double over = p.last - p.shut; if (over >= 0 && over < 2 * p.fast) p.lead = std::min(1.25 * p.fast, 0.4 * p.lead + 0.6 * over); p.shut = 0; }      // learnt: how much still falls after it is told to shut
            if (p.open && (p.last >= most - p.lead || k.m3 < 0.05 || !able || (p.still >= 12 && p.last - p.start > 0.3))) { p.done |= p.last >= most - p.lead || p.still >= 12 || (k.m3 < 0.05 && !k.rest.empty() && !boom && p.last - p.start > 0.3); if (p.done && p.last < most - p.lead && p.still < 12) p.ran = true; p.open = false; ml->Log(MOD, "%s: gate shut at %.2f m3 in the bed", s.name.c_str(), p.last); p.shut = std::max(0.001, p.last); p.still = 0; }
            else if (!p.open && !p.done && p.shut <= 0 && able && p.seen >= 3 && k.m3 > 1 && (!boom || k.m3 >= 4 || p.calm >= 6)) { if (p.last >= most - 0.5 * p.lead) p.done = true; else p.open = true, p.ran = false, p.still = 0, p.cab = all[cab].name, ml->Log(MOD, "%s: a truck with %.2f m3 in its bed. %s opens: %.1f m3 of %s in the bin", s.name.c_str(), p.last, p.cab.c_str(), k.m3, k.what.c_str()); }
            p.state = p.done ? 2 : able ? 1 : 3;
        }
        for (int i : gi) { auto c = gates.find(all[i].name); if (c != gates.end() && c->second.bin == s.name && !all[i].moving) turnedTo(s, *q, i, p.open && i == cab, site); }
        if (boom) {                                            // for the log: why a truck there gets nothing
            static std::map<std::string, int> dull; int& t_ = dull[s.name]; std::string near_; const double c_[3] = { 0, 0, q->z }; double h_[3]; SB_World(s.at, s.yaw, c_, h_);
            if (!truck) for (int i = 0; i < n; i++) if (strstr(all[i].name, "truck") || strstr(all[i].name, "_cat7") || strstr(all[i].name, "hauler")) if (flat(h_, all[i].at) < 9) near_ = all[i].name;
            if ((truck && !p.open && !p.done) || !near_.empty()) { if (t_++ % 30 == 8) { std::string has; char c[64]; snprintf(c, sizeof c, "%.1f %.20s", k.m3, k.what.c_str()); has = c; for (auto& r : k.rest) { snprintf(c, sizeof c, ", %.1f %.20s", r.second, r.first.c_str()); has += c; }
                if (truck) ml->Log(MOD, "%s: a truck with %.2f m3 waits. Holds %s; gate %s, able %d, seen %d, calm %d, state %d", s.name.c_str(), p.last, has.c_str(), cab >= 0 ? all[cab].name : "none", (int)able, p.seen, p.calm, p.state); else ml->Log(MOD, "%s: %s is near its head, but no bed is found under it. Holds %s; last %.2f, silent %d", s.name.c_str(), near_.c_str(), has.c_str(), p.last, p.silent); } } else t_ = 0; }
        // the bin's own board and card
        if (truck && k.box.empty()) {
            const double t = p.last * (m ? m->t : 1.6); k.t = t; k.st = p.state == 2 ? 2 : p.state == 1 ? 1 : 3;
            if (p.state == 2 && p.ran) snprintf(b, sizeof b, "%.1f t: that was all the %.20s. Drive on", t, m ? m->name : k.what.c_str()); else if (p.state == 2) snprintf(b, sizeof b, "Loaded: %.1f t. Drive on", t); else if (p.open && p.still >= 8) { snprintf(b, sizeof b, "Gate is open. Stop with the bed right under the spout"); if (p.still == 8) ml->Log(MOD, "%s: the gate has been open for 8 s and nothing came: CZ's filler sees no bed under it, or the account is empty", s.name.c_str()); } else if (!up || !on) b[0] = 0; else if (k.m3 < 0.05 || !m) snprintf(b, sizeof b, k.m3 < 0.05 ? boom ? "Waiting for the belt" : "The bin is empty: waiting for the conveyor" : "No gate cabinet is made for %.30s", k.what.c_str()); else if (boom && !p.open && k.m3 < 4) snprintf(b, sizeof b, "%.1f t in the truck. Gathering %s for the next pour", t, m->name); else snprintf(b, sizeof b, "Filling: %.1f t of %s", t, m->name);
            if (up && on && m && k.m3 >= 0.05 && cab < 0) snprintf(b, sizeof b, "Set a gate cabinet for %s beside the bin", m->name); if (b[0]) k.say = b; }
        else if (up && on && k.box.empty() && k.m3 >= 0.05) { if (p.state == 4) k.say = "Trucks need CZ's asphalt plant folders. Bulk boxes work"; else if (p.silent > 15) k.say = "Its script does not answer. See modloader.log"; else if (!m) snprintf(b, sizeof b, "%.0f m3 of %.30s: only for bulk boxes", k.m3, k.what.c_str()), k.say = b; else { const std::string a = alsoIn(k); snprintf(b, sizeof b, boom ? "%.0f t of %s ready. Stands still until a truck is under its boom" : cab < 0 ? "%.0f t of %s. For trucks, set its gate cabinet beside it" : a.empty() ? "%.0f t of %s. Stop a truck under it" : "%.0f t of %s, then %s. Stop a truck under it", k.m3 * m->t, m->name, a.c_str()); k.say = b; } }
    }
    for (auto it = pours.begin(); it != pours.end();) if (here.count(it->first)) ++it; else it = pours.erase(it);
    ReleaseSRWLockExclusive(&scaleLock);
}
// the shift board: its payload is seconds~loads~tonnes~m3~dollars
static void Shift(double sec) {                                // once a second, on the host
    static double since; since += sec; const bool keep = since >= 60; if (keep) since = 0;
    for (auto& d : devKind) if (d.second == 'H') { auto f = Fields(dev[d.first], 5); const double add[5] = { sec, shiftLoads, shiftTonnes, shiftM3, shiftUsd }; for (int j = 0; j < 5; j++) { char b[32]; snprintf(b, sizeof b, "%.2f", atof(f[j].c_str()) + add[j]); f[j] = b; } dev[d.first] = Joined(f); if (keep) devDirty = true; }
    shiftLoads = shiftTonnes = shiftM3 = shiftUsd = 0;
}
static std::vector<std::string> ShiftLines(const std::string& pay) {      // name and number, for the board and its card
    const auto f = Fields(pay, 5); double v[5]; for (int j = 0; j < 5; j++) v[j] = atof(f[j].c_str()); char b[32]; std::vector<std::string> o; const int m = (int)(v[0] / 60);
    snprintf(b, sizeof b, "%d:%02d", m / 60, m % 60); o.push_back(b); snprintf(b, sizeof b, "%.0f", v[1]); o.push_back(b); snprintf(b, sizeof b, "%.0f", v[2]); o.push_back(b); snprintf(b, sizeof b, "%.0f", v[3]); o.push_back(b); snprintf(b, sizeof b, "%.0f", v[4]); if (!strcmp(b, "-0")) strcpy(b, "0"); o.push_back(b); return o;
}
static bool BulkCard(const double* me, bool sees, const char** title, char* state, size_t sn, char* hint, size_t hn) {
    for (auto& f : bulks) { const Bulk_& q = f.second; if (flat(me, q.at) > 4.2 || fabs(me[1] - q.at[1]) > 4) continue; *title = "Bulk box"; if (!sees) { snprintf(state, sn, "The host's game keeps count of what is in it"); return true; }
        if (q.m3 < 0.05) snprintf(state, sn, "Empty. Holds %.0f m3", BULK_M3), snprintf(hint, hn, "Set it under a loadout or a surge bin"); else snprintf(state, sn, "%.1f of %.0f m3 of %.40s, %.1f t", q.m3, BULK_M3, q.what.c_str(), q.m3 * weightOf(q.what)), snprintf(hint, hn, "Stop at a tip, a feed, a sales silo or a plant to empty it"); return true; }
    return false;
}
