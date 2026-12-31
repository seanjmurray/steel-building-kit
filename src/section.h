// A section bolted together on the ground. A column may stand anywhere: the bolt key braces it where it stands, and the next one goes exactly one bay beside it. From there on the kit's
// own places hold. The pin key frees all of it for the crane, as one body (hoist.h); the bolt key at a foot over its plates, or the pin key on the ground, sets it down again
// what else may be braced where it stands: everything of ours that carries something, and stands or lies level by itself. A span or a hall is built on assembly stands
static bool basis(const char* id) {
    static std::unordered_map<std::string, bool> m; auto w = m.find(id); if (w != m.end()) return w->second; static const char* const NO[] = { "stl_m_beam", "stl_m_ramp", "stl_m_roof_s", "stl_m_ridge", "stl_rail", "stl_truss", "stl_tside", "stl_bowarch", "stl_tarm", "stl_nacelle", "stl_cap", "stl_m_rail" };
    bool is = false; const TagDef* t = tagOf(id); if (isPanel(id) && ours(id) && t && t->kg >= 250) { for (int s = 0; s < NSLOTS && !is; s++) is = !strcmp(SLOTS[s].host, id); for (auto q : NO) if (!strncmp(id, q, strlen(q))) is = false; } return m[id] = is;
}
static bool still_(const BodyRef& r) { return !awake_(r) || hypot(hypot(r.m.v[0], r.m.v[1]), r.m.v[2]) < .15; }
static bool standsUp(const SBPlaced& p) { if (colTall(p.id) <= 0) { if (!basis(p.id) || nails.count(p.name) || inHoist.count(p.name)) return false;
        // it hangs or lies where it belongs, only what carries it is not ready: then that is to be said, not braced in the air
        for (int s : slotsOf(p.id)) for (int h = 0; h < sectionN; h++) { if (strcmp(all[h].id, SLOTS[s].host) || all[h].moving) continue; double t[3]; aim(sectionN, p, all[h], SLOTS[s], t, false); if (hypot(p.at[0] - t[0], p.at[2] - t[2]) < 2.5 && fabs(p.at[1] - t[1]) < 3) return false; }
        BodyRef r; return !bodyAny(p, &r) || (upright_(r, 0.12) && still_(r)); } if (nails.count(p.name) || inHoist.count(p.name) || isScrap(p.name)) return false; BodyRef r; return !bodyAny(p, &r) || upright_(r, 0.12); }
// one bay beside a column that is braced: 8 m, or 4
static int besideOf(int n, int i, double t[3], float* yaw) {
    if (colTall(all[i].id) <= 0) return -1; int best = -1; double d = 1.8; for (int j = 0; j < n; j++) { if (j == i || colTall(all[j].id) <= 0 || !braced(all[j].name) || !near_(i, j)) continue;
        for (int k = 0; k < 8; k++) { const double a = k < 4 ? 8 : 4, o[3] = { k % 4 == 0 ? a : k % 4 == 1 ? -a : 0, 0, k % 4 == 2 ? a : k % 4 == 3 ? -a : 0 }; double w[3]; SB_World(all[j].at, all[j].yaw, o, w); const double e = hypot(all[i].at[0] - w[0], all[i].at[2] - w[2]); if (e >= d || fabs(all[i].at[1] - w[1]) > 1.5) continue;
            bool free_ = true; for (int q = 0; q < n && free_; q++) free_ = q == i || colTall(all[q].id) <= 0 || !nails.count(all[q].name) || dist(all[q].at, w) > 1; if (!free_) continue; d = e; best = j; memcpy(t, w, 24); *yaw = all[j].yaw; } }
    return best;
}
static std::string BraceIt(uintptr_t site, int n, int i, DWORD now) {
    const SBPlaced P = all[i]; double t[3] = { P.at[0], P.at[1], P.at[2] }; float yaw = P.yaw; const int j = besideOf(n, i, t, &yaw); keepIt(P.name, t, yaw, P.name, fullOf(P.id), now); keepBolts(P, nails[P.name]); SB_Put(site, P.machine, t, yaw); Snd("clang", t, 0.8, 0);
    ml->Log(MOD, "section: %s braced on the ground%s%s", P.name, j < 0 ? "" : ", in line with ", j < 0 ? "" : all[j].name); if (colTall(P.id) <= 0) return "Braced where it stands. Bolt the next part onto it, then lift it all as one"; return j < 0 ? "Braced. Stand the next column 8 m or 4 m beside it" : "Braced, in line. A beam fits between them now";
}
static int sectionOf(int n, int i, DWORD now) {      // how many parts hang together with it and with no foundation; 0: none, or not so. Asked for the piece you look at, every tick
    static std::string who; static DWORD at; static int was; if (who == all[i].name && now - at < 400) return was; who = all[i].name; at = now; was = 0; auto h = inHoist.find(who); if (h != inHoist.end()) return was = (int)hoists[h->second].p.size();
    std::vector<int> g; if ((nails.count(who) || colTall(all[i].id) > 0) && together(n, i, &g, true) && g.size() > 1) was = (int)g.size(); return was;
}
static std::string SectionKey(uintptr_t site, int n, int i, DWORD now) {
    sectionN = n;
    char b[200]; const std::string name = all[i].name; auto w = inHoist.find(name);
    if (w != inHoist.end()) {
        Hoist& h = hoists[w->second]; if (h.stage != 1) return "One moment: it is still being set down or picked up"; const rg::V up = rg::turn(h.w.R, { 0, 1, 0 }), x = rg::turn(h.w.R, { 1, 0, 0 }); if (rg::len(h.w.v) > 0.25 || rg::len(h.w.w) > 0.15) return "It still moves"; if (acos(std::min(1.0, up[1])) > 0.24) return "It leans too much: set it down level first";
        const float a = (float)atan2(-x[2], x[0]); const Hung& o = h.p[0]; const TagDef* t = tagOf(o.id.c_str()); const rg::V c = h.w.placeOf(h.w.p[0]); double m[3], at[3]; const double zero[3] = { 0, 0, 0 }; SB_World(zero, o.yaw + a, t->mid, m); for (int k = 0; k < 3; k++) at[k] = c[k] - m[k];
        HoistFree(h); HoistPut(site, h, 0, at, o.yaw + a, now); HoistFeet(h, now, true); for (auto& q : h.p) if (colTall(q.id.c_str()) > 0 && !nails.count(q.name)) keepIt(q.name, q.at, q.yaw, q.name, fullOf(q.id.c_str()), now); snprintf(b, sizeof b, "Set down and braced: %zu parts", h.p.size()); ml->Log(MOD, "section: %s", b); return b; }
    std::vector<int> g; if (!together(n, i, &g, true)) return "It is bolted to a foundation. Take the bolts out at its feet first"; if (g.size() < 2) return "Nothing is bolted to it yet";
    std::vector<SBPlaced> G_; for (int k : g) G_.push_back(all[k]); const int chains = liftPlan(G_).n; double kg = 0; std::map<std::string, std::pair<Nail, Kept>> had; std::set<std::string> feet;      // what stood by itself, on an assembly stand, or by one that did (it lay on a stand before)
    for (int k : g) { kg += kgOf(all[k]); auto q = nails.find(all[k].name); if (q == nails.end()) continue; const int o = byName(n, q->second.host); if (braced(all[k].name) || (o >= 0 && stand_(all[o].id)) || (q->second.slot == KEEP && !cutOf(all[k].id) && colTall(all[k].id) <= 0 && braced(q->second.host) && colTall(all[std::max(0, o)].id) <= 0)) feet.insert(all[k].name); }
    for (auto& f : feet) had[f] = { nails[f], kept_[f] }; for (auto& f : feet) nails.erase(f), kept_.erase(f);
    if (!HoistBegin(site, n, i, now, true, &g)) { for (auto& k : had) { nails[k.first] = k.second.first; if (k.second.first.slot == KEEP) kept_[k.first] = k.second.second; } return "It can not come loose yet. Try again in a moment"; }
    hoists.back().feet = feet; keptNew = true; Snd("snap", all[i].at, 0.6, 0); snprintf(b, sizeof b, "%zu parts, %.1f t, free as one. %s", g.size(), kg / 1000, chains == 1 ? "Hook the green light" : chains ? "Chains to the green lights" : "Hook the crane to any of them"); ml->Log(MOD, "section: %s", b); return b;
}
static bool SectionAsk(uintptr_t site, int n, const Peer& who, const std::string& s, bool may, DWORD now) { if (s.compare(0, 6, "#join ")) return false; const int i = byName(n, s.substr(6)); link_.Tell(who.id, !may ? "The host has not given you a wrench yet" : i < 0 ? "It is gone" : SectionKey(site, n, i, now)); return true; }
