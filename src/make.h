// Manufacturing. A steelworks melts iron ore from the belts, a workshop makes steel parts of it, a precast plant makes concrete parts of
// gravel and sand. Finished parts wait in stock. They are taken in the building menu like any other piece, and the price is paid back when one
// has been set down. (The game's own delivery does not know them: CZ Site Build keeps its pieces out of the shop.)
#include "recipes.h"
struct Plant { double stock, prog; int what; std::string note; };      // stock: tonnes; what: which part, from 0
static std::map<std::string, Plant> plants; static double steelMade, partsMade; static std::map<std::string, int> ready; static std::map<std::string, DWORD> worked; static std::map<std::string, bool> busy_; static void Works(const std::string& n) { worked[n] = GetTickCount(); }      // worked: when it last did something; busy_: smoke rises from these
static std::map<std::string, bool> known_; static const int READY_MOST = 12;
static const double MILL_HOLDS = 60, CAST_HOLDS = 60, ORE_STEEL = 1.5, MELT = 3.0, FAB_T = 2.4, CAST_T = 6.0, STEEL_REACH = 60, STEEL_USD = 600, CONC_T = 2.0;      // t; t; t of steel out of a m3 of ore; t a minute melted; t a minute worked; m; $ a t; t in a m3 of gravel
static double steelOf() { return steelMade; } static double partsOf() { return partsMade; }
static bool isIron(const std::string& m) { return m.find("iron") != std::string::npos; }
static bool runs_(const std::string& n) { for (auto& q : ran) if (q.name == n) return true; return false; }      // it had power a second ago
static int recipes(const char* id) { return !strcmp(id, "stl_fab") ? NSTEEL + 1 : !strcmp(id, "stl_cast") ? NCONC : 0; }      // a workshop can also sell the steel as it is
static const Recipe* recipeOf(const char* id, int what) { return !strcmp(id, "stl_fab") ? what >= 0 && what < NSTEEL ? &RSTEEL[what] : 0 : what >= 0 && what < NCONC ? &RCONC[what] : 0; }
static bool plantTakes(int kind, const std::string& m) { return kind == 8 ? isIron(m) : m == "gravel" || m == "sand"; }
static double plantRoom(int kind, const std::string& n) { auto p = plants.find(n); return (kind == 8 ? MILL_HOLDS : CAST_HOLDS) - (p == plants.end() ? 0 : p->second.stock); }
static void ApiEvent(const char* kind, const std::string& who, const std::string& what, double amount);      // api.h
static bool under(const std::string& n); static const double ROOF_FAST = 1.25, ROOF_STEEL = 1.15;
static void GivePlant(int kind, const std::string& n, double m3) { Works(n); if (kind == 8) { const double t = m3 * ORE_STEEL * (under(n) ? ROOF_STEEL : 1); plants[n].stock += t; steelMade += t; } else plants[n].stock += m3 * CONC_T; }
// a bolted roof over a machine: floors above it count as well
static std::map<std::string, bool> roofed_; static std::map<std::string, double> roofTop_;      // and where a chimney comes out of it, in the world
// machines with a chimney: where it stands, how high it is, how wide
struct Flue { const char* id; double x, z, top, r; }; static const Flue FLUES[] = { { "stl_mill", -2.5, 2.95, 9.2, 0.42 }, { "stl_press", -0.9, 0.3, 6.5, 0.2 } };
static const Flue* flueOf(const char* id) { for (auto& f : FLUES) if (!strcmp(f.id, id)) return &f; return NULL; }
static double flueEnd(const char* id, const std::string& n, const double* at) { const Flue* f = flueOf(id); auto t = roofTop_.find(n); return !f || t == roofTop_.end() ? 0 : std::max(f->top, t->second + 1.5 - at[1]); }      // in the piece; 0: no roof over it
static bool under(const std::string& n) { auto r = roofed_.find(n); return r != roofed_.end() && r->second; }
static bool pressRoof(const std::string& n) { return under(n); }
static bool wantsRoof(const char* id, double* x, double* z) { if (!strcmp(id, "stl_mill")) *x = 3.2, *z = 3.4; else if (!strcmp(id, "stl_winder")) *x = 1.7, *z = 2.3; else if (!strcmp(id, "stl_press")) *x = 2, *z = 3; else return false; return true; }
static void Roofs(int n) {                                      // once a second, on every player's game: from the pieces alone
    std::vector<int> R; for (int i = 0; i < n; i++) if (!all[i].moving && (!strcmp(all[i].id, "stl_roof") || !strcmp(all[i].id, "stl_m_roof_s") || (frameTop(all[i].id) && !frameSlab(all[i].id) && !frameForm(all[i].id) && strncmp(all[i].id, "stl_m_open", 10))) && bolted(all[i].name) != 0) R.push_back(i);
    std::map<std::string, bool> v; std::map<std::string, double> tops; for (int m = 0; m < n; m++) { const SBPlaced& s = all[m]; double hx, hz; if (s.moving || !wantsRoof(s.id, &hx, &hz)) continue; int dry = 0;
        if (const Flue* f = flueOf(s.id)) { const double p[3] = { f->x, 0, f->z }; double w[3], l[3], top = -1e9; SB_World(s.at, s.yaw, p, w);
            for (int i : R) { Local(all[i].at, all[i].yaw, w, l); const bool gable = !strcmp(all[i].id, "stl_roof"), slope_ = !strcmp(all[i].id, "stl_m_roof_s"); if (l[1] < -2 && (gable ? fabs(l[0]) < 3.8 && fabs(l[2]) < 3.05 : frameIn(*frameTop(slope_ ? "stl_m_roof" : all[i].id), l[0], l[2], 0.05))) top = std::max(top, all[i].at[1] + (gable ? 0.62 - 0.163 * l[0] : slope_ ? 1.3 : 0.2)); }
            if (top > s.at[1] + f->top - 6 && top < s.at[1] + f->top + 12) tops[s.name] = top; }
        for (int k = 0; k < 5; k++) { const double p[3] = { k ? (k & 1 ? hx : -hx) : 0, 0, k ? (k > 2 ? hz : -hz) : 0 }; double w[3], l[3]; SB_World(s.at, s.yaw, p, w);
            for (int i : R) { Local(all[i].at, all[i].yaw, w, l); const bool gable = !strcmp(all[i].id, "stl_roof"); if (l[1] < -2 && (gable ? fabs(l[0]) < 3.8 && fabs(l[2]) < 3.05 : frameIn(*frameTop(!strcmp(all[i].id, "stl_m_roof_s") ? "stl_m_roof" : all[i].id), l[0], l[2], 0.05))) { dry++; break; } } }
        v[s.name] = dry == 5; auto o = roofed_.find(s.name); if (o != roofed_.end() && !o->second && dry == 5) { const char* t = !strcmp(s.id, "stl_mill") ? "Steelworks under a roof: 15% more steel" : !strcmp(s.id, "stl_winder") ? "Winder under a roof: hoists 25% faster" : "Coal press under a roof: 25% faster"; ml->Toast(t); ml->Log(MOD, "%s: %s", s.name, t); } }
    roofed_.swap(v); roofTop_.swap(tops);
}
static void ChangePlant(const std::string& n) { for (auto& s : stand) if (s.name == n && recipes(s.id)) { Plant& p = plants[n]; p.what = (p.what + 1) % recipes(s.id); p.prog = 0; } }
static const Recipe* partOf(const char* id) { for (int k = 0; k < NSTEEL; k++) if (!strcmp(RSTEEL[k].id, id)) return &RSTEEL[k]; for (int k = 0; k < NCONC; k++) if (!strcmp(RCONC[k].id, id)) return &RCONC[k]; return 0; }
static void KeepReady() { static std::string said = "?"; std::string o; for (auto& q : ready) if (q.second > 0) o += (o.empty() ? "" : ",") + q.first + "=" + std::to_string(q.second); if (o.empty()) o = "none"; if (o != said) { said = o; LongSet(ml, MOD, "ready", o); } }
static void RecallReady() { ready.clear(); const std::string s = LongGet(ml, MOD, "ready") + ","; for (size_t a = 0, b; (b = s.find(',', a)) != std::string::npos; a = b + 1) { char i[64]; int c; if (sscanf(s.substr(a, b - a).c_str(), " %63[^=]=%d", i, &c) == 2 && partOf(i) && c > 0) ready[i] = std::min(c, READY_MOST); } }
// a new piece set down: if one like it waits in stock, it was that one. In hand it does not count, and one that is only moved is no new one
static void Taken(int n, bool young) {
    struct New { double at[3]; int s; }; static std::map<std::string, New> fresh; std::map<std::string, bool> now_k; std::map<std::string, New> f2;
    for (int i = 0; i < n; i++) if (!strncmp(all[i].id, "stl_", 4)) {
        if (known_.count(all[i].name) || young) { now_k[all[i].name] = true; continue; } if (all[i].moving) continue;
        New w = { { all[i].at[0], all[i].at[1], all[i].at[2] }, 0 }; auto o = fresh.find(all[i].name); if (o != fresh.end()) w.s = o->second.s + 1; if (w.s < 2) { f2[all[i].name] = w; continue; }
        now_k[all[i].name] = true; auto q = ready.find(all[i].id); const Recipe* p = partOf(all[i].id); if (!p || q == ready.end() || q->second < 1) continue;
        q->second--; bill -= p->usd; char b[96]; snprintf(b, sizeof b, "From your own plant: $%.0f paid back. %d left", p->usd, q->second); ml->Toast(b); ml->Log(MOD, "%s came out of stock, $%.0f paid back, %d left", all[i].name, p->usd, q->second); KeepReady();
    }
    known_.swap(now_k); fresh.swap(f2);
}
static void Make(int n, double sec) {                           // once a second, on the host
    (void)n; std::map<std::string, bool> here; for (auto& s : stand) if (!strcmp(s.id, "stl_mill") || recipes(s.id)) { here[s.name] = true; if (!plants.count(s.name)) { int v = 0; Plant p; p.stock = p.prog = 0; p.what = 0; if (Recall("plants", s.name.c_str(), s.at, &v)) { p.stock = (v % 1000000) / 100.0; p.what = v / 1000000; p.what = recipes(s.id) ? p.what % recipes(s.id) : 0; } plants[s.name] = p; } }
    for (auto it = plants.begin(); it != plants.end();) if (here.count(it->first)) ++it; else it = plants.erase(it);
    for (auto& s : stand) {
        if (!strcmp(s.id, "stl_mill")) { Plant& p = plants[s.name]; const bool on = runs_(s.name); char b[96]; if (!on) p.note = noPower(s.name); else if (p.stock < 0.05) p.note = "Waits for iron ore from a conveyor"; else { snprintf(b, sizeof b, "%.0f t of steel ready", p.stock); p.note = b; } continue; }
        if (!recipes(s.id)) continue; Plant& p = plants[s.name]; const bool fab = !strcmp(s.id, "stl_fab"); char b[96]; const Recipe* r = recipeOf(s.id, p.what);
        if (!runs_(s.name)) { p.note = noPower(s.name); continue; }
        double have_ = p.stock; if (fab) { have_ = 0; for (auto& m : stand) if (!strcmp(m.id, "stl_mill") && flat(m.at, s.at) <= STEEL_REACH) have_ += plants[m.name].stock; }
        auto take = [&](double t) { if (!fab) { p.stock = std::max(0.0, p.stock - t); return; } for (auto& m : stand) if (t > 0 && !strcmp(m.id, "stl_mill") && flat(m.at, s.at) <= STEEL_REACH) { double& q = plants[m.name].stock; const double d = std::min(q, t); q -= d; t -= d; } };
        if (!r) { const double d = std::min(have_, FAB_T * sec / 60); take(d); bill -= d * STEEL_USD; if (d > 0) Works(s.name), snprintf(b, sizeof b, "Selling steel: $%.0f a minute", d * STEEL_USD * 60 / sec); else snprintf(b, sizeof b, "No steel. A steelworks within 60 m makes it"); p.note = b; continue; }
        const int got = ready.count(r->id) ? ready[r->id] : 0; if (got >= READY_MOST) { snprintf(b, sizeof b, "%d ready, the store is full", got); p.note = b; continue; }
        const double d = std::min(std::min(have_, r->t * (1 - p.prog)), (fab ? FAB_T : CAST_T) * sec / 60);
        if (d > 0) { Works(s.name); take(d); p.prog += d / r->t; snprintf(b, sizeof b, "%.0f%% made. %d ready", std::min(100.0, p.prog * 100), got); } else snprintf(b, sizeof b, fab ? "No steel. A steelworks within 60 m makes it" : "Needs gravel and sand from a conveyor"); p.note = b;
        if (p.prog > 0.9999) { p.prog = 0; partsMade++; ready[r->id]++; ApiEvent("part_made", s.name, r->id, 1); KeepReady(); snprintf(b, sizeof b, "%.40s ready: free in the building menu", r->name); ml->Toast(b); ml->Log(MOD, "%s: made a %s, %d in stock", s.name.c_str(), r->id, ready[r->id]); }
    }
}
static void KeepPlants() { std::vector<Kept> a; for (auto& s : stand) if (plants.count(s.name)) { const Plant& p = plants[s.name]; a.push_back({ s.name, s.at[0], s.at[2], p.what * 1000000 + (int)std::min(999999.0, p.stock * 100) }); } if (!a.empty()) Keep("plants", a); }
static bool MakeCard(const double* me, bool may, bool take, MLCard* c, char* state, size_t ns, char* hint, size_t nh, char* key, size_t nk) {
    for (auto& s : stand) {
        const bool mill = !strcmp(s.id, "stl_mill"); if (!mill && !recipes(s.id)) continue; if (flat(s.at, me) > (mill ? 6.5 : 7.5) || fabs(s.at[1] - me[1]) > 8) continue; auto q = plants.find(s.name); if (q == plants.end()) continue; const Plant& p = q->second;
        c->title = mill ? "Steelworks" : !strcmp(s.id, "stl_fab") ? "Workshop" : "Precast plant"; if (mill) { snprintf(state, ns, "%s", p.note.c_str()); snprintf(hint, nh, under(s.name) ? "Under a roof: 15%% more steel. A workshop within 60 m uses it" : "A bolted roof over it: 15%% more steel. A workshop within 60 m uses it"); return true; }
        const Recipe* r = recipeOf(s.id, p.what); snprintf(state, ns, "%s: %s", r ? r->name : "Steel to sell", p.note.c_str()); const int got = r && ready.count(r->id) ? ready[r->id] : 0;
        if (got > 0) snprintf(hint, nh, "Take it in the building menu: $%.0f comes back", r->usd); else if (strcmp(s.id, "stl_fab")) snprintf(hint, nh, "%.0f t of gravel and sand in it, one takes %.1f t", p.stock, r ? r->t : 0.0); else if (r) snprintf(hint, nh, "Takes %.1f t of steel", r->t); else snprintf(hint, nh, "Sold as it is, $%.0f a tonne", STEEL_USD);
        if (may) { ml->KeyName(MOD, "take", key, nk); c->keys = 1; c->key[0] = key; c->what[0] = "Make something else"; if (take) { if (isHost) ChangePlant(s.name); else if (!link_.Ask("K " + s.name)) ml->Toast("The host's game does not answer"); } } return true;
    }
    return false;
}
