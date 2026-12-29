// The quarry: what goes where along the belts. A sorting station sends one class of material ahead and the rest to its side; a sales silo
// pays by the cubic metre; the shaft of a headframe with a running winder hoists rock and ore.
static bool binTakes(const std::string& n, const std::string& m); static bool binRoom(const std::string& n); static void GiveBin(const std::string& n, const std::string& m, double m3); static void Moved_(double m3);      // load.h
enum { M_ORE, M_STONE, M_SOIL }; static const char* const CLASS[3] = { "Ore", "Stone", "Soil" };
static int classOf(const std::string& m) {
    static const char* const STONE[] = { "rock", "gravel", "moraine", "asphalt", "concrete", "sand" }; static const char* const SOIL[] = { "clay", "dirt", "topsoil", "duff", "ice", "snow" };
    for (auto s : STONE) if (m == s) return M_STONE; for (auto s : SOIL) if (m == s) return M_SOIL; return M_ORE;      // whatever else a map has is worth digging for
}
static double priceOf(const std::string& m) {                  // $ for a cubic metre at the station: its price a tonne times its weight
    static const struct { const char* id; double usd; } P[] = { { "rock", 135 }, { "gravel", 72 }, { "moraine", 18 }, { "asphalt", 24 }, { "concrete", 24 }, { "sand", 48 }, { "clay", 16 }, { "dirt", 16 }, { "topsoil", 13 }, { "duff", 13 }, { "ice", 0 }, { "snow", 0 } };
    for (auto& p : P) if (m == p.id) return p.usd; if (m.find("azurite") != std::string::npos) return 1800; if (m.find("quartz") != std::string::npos) return m.find("gravel") != std::string::npos ? 1650 : 1870; return 600;
}
struct Silo { std::map<std::string, double> in; double money, rate; std::string last; }; static std::map<std::string, Silo> silos; static std::map<std::string, int> sortMode; static std::map<std::string, double> shaftRate;
static bool under(const std::string& n);
static const double SILO_M3 = 60, SELL_RATE = 1.5, HOIST = 3.0;  // m3 it holds; m3 a second it sells; m3 a minute out of a shaft
static double minedOf() { return floor(minedDone); }
static double siloM3(const std::string& n) { double t = 0; auto s = silos.find(n); if (s != silos.end()) for (auto& m : s->second.in) t += m.second; return t; }
static double dueMost(int r) { return ran[r].big ? 60 : 20; }
static void Follow(const std::string& feed, const std::vector<Ran>& ran_, std::vector<int>& from, std::vector<int>& via, std::vector<int>& found) {
    auto runs = [&](const std::string& n) { for (size_t k = 0; k < ran_.size(); k++) if (ran_[k].kind != 2 && ran_[k].kind != 3 && ran_[k].name == n) return (int)k; return -1; };
    std::vector<std::pair<std::string, int>> todo; todo.push_back({ feed, -1 });
    for (size_t q = 0; q < todo.size(); q++) { const std::string here = todo[q].first; const int me = todo[q].second; const bool sorts = me >= 0 && ran_[me].kind == 5;
        for (auto& e : ends_) if (e.to >= 0 && stand[e.s].name == here && !(sorts && ENDDEF[e.d].side < 0)) {
            const End& t = ends_[e.to]; const int k = runs(stand[t.s].name); if (k < 0 || from[k] != -2 || (ran_[k].kind == 5 && ENDDEF[t.d].side > 0)) continue;      // into a sorter only at its back
            from[k] = me; via[k] = sorts ? ENDDEF[e.d].alongX : -1; if (ran_[k].kind == 0 || ran_[k].kind == 5) todo.push_back({ ran_[k].name, k }); else found.push_back(k);
        } }
}
static std::string Stopped(const std::string& feed) {           // the first machine on the belts from here that does not run, and why; "" when the belts themselves just end
    std::vector<std::string> todo = { feed }, seen_ = { feed }; auto runs = [&](const std::string& n) { for (auto& r : ran) if (r.name == n) return true; return false; };
    for (size_t q = 0; q < todo.size(); q++) { const std::string here = todo[q]; for (auto& e : ends_) if (e.to >= 0 && ENDDEF[e.d].what == 0 && stand[e.s].name == here) {
        const std::string to = stand[ends_[e.to].s].name; if (std::find(seen_.begin(), seen_.end(), to) != seen_.end()) continue; seen_.push_back(to); if (runs(to)) { todo.push_back(to); continue; }
        for (auto& k : nodes) if (k.name == to && k.user) { char b[90]; std::string w = k.user->what; w[0] = (char)tolower((unsigned char)w[0]); snprintf(b, sizeof b, "the %s on its belts stands still: %s", w.c_str(), starved.count(to) ? "not enough power on its line" : "no cable to it"); return b; } } }
    return "";
}
static Way WayOf(const std::string& source, const double* at) { Way w; w.from.assign(ran.size(), -2); w.via.assign(ran.size(), -1); w.crusher = w.screen = false; for (auto& q : ran) { w.crusher |= q.kind == 2 && flat(q.at, at) <= FEED_REACH; w.screen |= q.kind == 3; } Follow(source, ran, w.from, w.via, w.ends); return w; }
static bool Passes(const Way& w, int end, const std::string& m) { for (int k = end; k >= 0; k = w.from[k]) { const int p = w.from[k]; if (p >= 0 && ran[p].kind == 5) { auto s = sortMode.find(ran[p].name); const bool ahead = classOf(m) == (s == sortMode.end() ? M_ORE : s->second); if (ahead != (w.via[k] == 0)) return false; } } return true; }
static std::string madeOf(const Way& w, const std::string& m) { return w.crusher && numbers.count("gravel") && crushedOf(m) > 0 ? "gravel" : m; }
static double forMill(const Way& w, const std::string& m) { return m == "gravel" ? 1.0 : w.crusher ? crushedOf(m) : 0.0; }
static bool plant_(int e) { return ran[e].kind == 8 || ran[e].kind == 9; }
static bool hasRoom(int e) { return plant_(e) ? plantRoom(ran[e].kind, ran[e].name) > 1 : ran[e].kind == 1 ? dueOf(ran[e].name) < dueMost(e) : ran[e].kind == 6 ? siloM3(ran[e].name) < SILO_M3 - 5 : ran[e].kind == 11 ? binRoom(ran[e].name) : GravelRoom(ran[e].name) > 0.5; }
static bool Takes(const Way& w, int e, const std::string& m) { return plant_(e) ? plantTakes(ran[e].kind, madeOf(w, m)) && Passes(w, e, madeOf(w, m)) : ran[e].kind == 4 ? forMill(w, m) > 0 && Passes(w, e, "gravel") : (ran[e].kind != 11 || binTakes(ran[e].name, madeOf(w, m))) && Passes(w, e, madeOf(w, m)); }
static bool CanGo(const Way& w, const std::string& m) { for (int e : w.ends) if (Takes(w, e, m) && hasRoom(e)) return true; return false; }
static bool HasPlace(const Way& w, const std::string& m) { for (int e : w.ends) if (Takes(w, e, m)) return true; return false; }
static void Light(const Way& w, int end) { for (int k = w.from[end], to = end; k >= 0; to = k, k = w.from[k]) { const double fx = sin(ran[k].yaw), fz = cos(ran[k].yaw); carrying[ran[k].name] = std::make_pair((ran[to].at[0] - ran[k].at[0]) * fx + (ran[to].at[2] - ran[k].at[2]) * fz < 0 ? -1 : 1, 9.0); } }
static void SendOff(const Way& w, std::map<std::string, double>& got) {      // everything that came in goes to where it can: presses first, then stackers and silos alike
    for (auto& g : got) if (g.second > 0) {
        std::vector<int> mills, L, open, P; for (int e : w.ends) if (plant_(e) && Takes(w, e, g.first) && hasRoom(e)) P.push_back(e);      // a plant that needs it comes before all others
        if (!P.empty()) { const std::string made = madeOf(w, g.first); for (int e : P) { GivePlant(ran[e].kind, ran[e].name, g.second * (made != g.first ? crushedOf(g.first) : 1) / P.size()); Light(w, e); } Moved_(g.second); g.second = 0; continue; }
        for (int e : w.ends) if (!plant_(e) && Takes(w, e, g.first)) { if (ran[e].kind == 4) { if (GravelRoom(ran[e].name) > 0.5) mills.push_back(e); } else { L.push_back(e); if (hasRoom(e)) open.push_back(e); } }
        if (!mills.empty()) { const double c = forMill(w, g.first); for (int e : mills) { GiveGravel(ran[e].name, g.second * c / mills.size()); Light(w, e); } Moved_(g.second); g.second = 0; continue; }
        if (!open.empty()) L = open; if (L.empty()) continue;
        const std::string made = madeOf(w, g.first); const double m3 = g.second * (made != g.first ? crushedOf(g.first) : 1) / L.size();
        for (size_t e = 0; e < L.size(); e++) { const std::string what = made == "gravel" && made != g.first && w.screen && e % 2 && numbers.count("sand") ? "sand" : made; if (ran[L[e]].kind == 11) GiveBin(ran[L[e]].name, made, m3); else if (ran[L[e]].kind == 6) silos[ran[L[e]].name].in[what] += m3; else due[ran[L[e]].name][what] += m3; Light(w, L[e]); }
        Moved_(g.second); g.second = 0;
    }
}
// once a second: silos sell, shafts hoist
static void Quarry(double sec) {
    char v[16] = ""; ml->Setting(MOD, "ore_pay", v, sizeof v); double pay = atof(v); if (!(pay >= 0 && pay <= 1000) || !v[0]) pay = 75;
    std::map<std::string, bool> here;
    for (size_t k = 0; k < ran.size(); k++) if (ran[k].kind == 6) {
        here[ran[k].name] = true; Silo& s = silos[ran[k].name]; double left = SELL_RATE * sec, cash = 0; for (auto& m : s.in) if (m.second > 0 && left > 0) { const double d = std::min(left, m.second); m.second -= d; left -= d; cash += d * priceOf(m.first) * pay / 100; minedDone += d; s.last = m.first; }
        s.money += cash; s.rate += (cash * 60 / std::max(0.1, sec) - s.rate) * std::min(1.0, sec / 20); bill -= cash;
    }
    for (auto it = silos.begin(); it != silos.end();) { bool there = here.count(it->first) != 0; for (auto& s : stand) there |= s.name == it->first; if (there) ++it; else it = silos.erase(it); }      // no power is no reason to lose what is in it
    static std::map<std::string, std::map<std::string, double>> up; shaftRate.clear();
    for (auto& s : stand) if (!strcmp(s.id, "stl_sheave")) {
        int f = s.i; for (int c = 0; c < 8 && hostOf[f] >= 0; c++) f = hostOf[f]; if (strcmp(all[f].id, "stl_hfoot")) continue;
        bool winds = false, dry = false; for (auto& q : ran) { const bool w_ = q.kind == 7 && flat(q.at, all[f].at) <= 40; winds |= w_; dry |= w_ && under(q.name); } double& rate = shaftRate[all[f].name]; rate = winds ? 0 : -1; if (!winds) continue;
        const Way w = WayOf(all[f].name, all[f].at); auto& g = up[all[f].name]; std::string ore; for (auto& m : numbers) if (classOf(m.first) == M_ORE) ore = m.first; bool sells = false, melts = false; for (int e : w.ends) sells |= ran[e].kind == 6, melts |= ran[e].kind == 8; if (melts && !isIron(ore)) { ore = "ironstone"; for (auto& m : numbers) if (isIron(m.first)) ore = m.first; } if (ore.empty() && sells) ore = "ironstone";
        const double m3 = HOIST * (dry ? 1.25 : 1) * sec / 60; for (int k = 0; k < 2; k++) { const std::string m = k ? ore : "rock"; if (m.empty() || !CanGo(w, m)) continue; const double d = m3 * (k ? 0.3 : ore.empty() ? 1 : 0.7); g[m] += d; rate += d * 60 / sec; }
        SendOff(w, g);
    }
}
static void KeepSorters() { std::string o; for (auto& s : sortMode) if (s.second) o += (o.empty() ? "" : ",") + s.first + "=" + std::to_string(s.second); static std::string said = "?"; if (o.empty()) o = "none"; if (o != said) { said = o; LongSet(ml, MOD, "sorters", o); } }
static void RecallSorters() { sortMode.clear(); const std::string s = LongGet(ml, MOD, "sorters") + ","; for (size_t a = 0, b; (b = s.find(',', a)) != std::string::npos; a = b + 1) { char n[96]; int m; if (sscanf(s.substr(a, b - a).c_str(), " %95[^=]=%d", n, &m) == 2 && m >= 0 && m < 3) sortMode[n] = m; } }
static bool QuarryCard(const double* me, bool acts, bool sees, bool take, MLCard* c, char* state, size_t ns, char* hint, size_t nh, char* key, size_t nk) {
    for (auto& s : stand) {
        const int k = !strcmp(s.id, "stl_sort") ? 0 : !strcmp(s.id, "stl_sell") ? 1 : !strcmp(s.id, "stl_hfoot") ? 2 : -1; if (k < 0 || flat(s.at, me) > (k == 2 ? 6 : 5.5) || fabs(s.at[1] - me[1]) > 8) continue;
        bool on = false; for (auto& q : nodes) on |= q.user && q.on && q.name == s.name;
        if (k == 0) {
            c->title = "Sorting station"; const int m = sortMode.count(s.name) ? sortMode[s.name] : 0; snprintf(state, ns, "%s goes ahead, the rest to the side", CLASS[m]); snprintf(hint, nh, !on ? "Not running: set a wooden line pole within 40 m" : "Ahead: yellow chute. Side: grey chute");
            if (acts || mine() >= 1) { ml->KeyName(MOD, "take", key, nk); c->keys = 1; c->key[0] = key; c->what[0] = "Change what goes ahead"; if (take) { if (acts) { sortMode[s.name] = (m + 1) % 3; KeepSorters(); } else if (!link_.Ask("K " + s.name)) ml->Toast("The host's game does not answer"); } }
        } else if (k == 1) {
            c->title = "Sales silo"; const double in = siloM3(s.name); auto q = silos.find(s.name); const double r = q == silos.end() ? 0 : q->second.rate;
            if (r > 1) snprintf(state, ns, "Selling: $%.0f a minute. %.0f m3 in it", r, in); else snprintf(state, ns, in > 0.5 ? "%.0f m3 in it" : "Empty. Lead a conveyor to its yellow mark", in);
            if (!on) snprintf(hint, nh, "Not running: set a wooden line pole within 40 m"); else if (q != silos.end() && q->second.money > 0) snprintf(hint, nh, "$%.0f so far. Last: %.30s", q->second.money, q->second.last.c_str());
        } else {
            auto r = shaftRate.find(s.name); if (r == shaftRate.end()) continue; c->title = "Mine shaft"; if (r->second < 0) snprintf(state, ns, "Needs a running winder within 40 m"); else if (r->second < 0.01) snprintf(state, ns, "Ready. Nothing takes what it hoists"), snprintf(hint, nh, "Link conveyors from its yellow chute to a stacker or a sales silo"); else { snprintf(state, ns, "Hoisting %.1f m3 of rock and ore a minute", r->second); snprintf(hint, nh, r->second > HOIST * 1.02 ? "The winder is under a roof: 25%% faster" : "A bolted roof over the winder makes it 25%% faster"); }
        }
        (void)sees; return true;
    }
    return false;
}
