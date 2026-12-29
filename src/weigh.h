// The truck scale and its board, and the water wheel. The scale's own script (stl_scale_step.luau) finds the m3 in the truck beds.
// loadout bins and bulk boxes: load.h. what, m3: the material it gives off now; rest: what else lies in it
struct Bin { std::string what, box, say; double m3, t, had; int st; std::map<std::string, double> rest; }; static std::map<std::string, Bin> bins;       // box: the one under it; t: what is in that one; had: when it came; st: 0 none, 1 filling, 2 has its load, 3 cannot
struct Bulk_ { std::string what; double m3; int still; double at[3]; bool under; }; static std::map<std::string, Bulk_> bulks;
static const double BULK_M3 = 16, BIN_FILL = 0.5, BULK_OUT = 0.8;      // m3 in a box; m3 a second into it; and out of it
struct Pour { double at[3], last, start, stock, lead, shut, peak; int state, silent, seen, still; bool open, done, ran; int dry; double left, most; std::string cab; std::map<std::string, double> owed; double fast; bool wide; double bed, cut, held; int calm; }; static std::map<std::string, Pour> pours;      // by bin. last: m3 in the truck's bed, -1 none; lead: what still falls after the gate shuts; state: 0 no truck, 1 filling, 2 done, 3 cannot; left: a load that drove off
// where a machine lets its material go, in its own frame, and how high it stands over the ground
// side: where its row of gate cabinets stands, step: one from the next; y: where the material leaves CZ's chute; most: m3 it holds; big: 0 takes the small cabinets, 1 the large ones, which pour four times as fast, 2 both
struct Mouth { const char* id; double z, ground, top, side, step, y, most; int big; }; static const Mouth MOUTHS[] = { { "stl_lo_l", 0, -0.3, 6.35, 4.9, 0.9, 5.4, 80, 0 }, { "stl_bin", 0, -6.3, -0.3, 4.9, 0.9, 5.4, 40, 0 }, { "stl_stkb", 14.7, -0.3, 8.45, 4.9, 0.9, 5.4, 60, 2 }, { "stl_lo2_l", 0, -0.3, 9.7, 8.6, 1.3, 8.7, 300, 1 } };
static bool loLegs(const char* id) { return !strcmp(id, "stl_lo_l") || !strcmp(id, "stl_lo2_l"); }
static bool isScale(const char* id) { return !strcmp(id, "stl_scale") || !strcmp(id, "stl_scale2"); }
static double scaleX(const char* id) { return id[9] == '2' ? 5.9 : 3.3; } static double scaleZ(const char* id) { return id[9] == '2' ? 13 : 8; }      // half its deck
static double offScale(const char* id, const double* at, float yaw, const double* p) { const double C = cos(yaw), S = sin(yaw), dx = p[0] - at[0], dz = p[2] - at[2]; return hypot(std::max(0.0, fabs(dx * S + dz * C) - scaleZ(id)), std::max(0.0, fabs(dx * C - dz * S) - scaleX(id))); }      // m from the edge of the deck
static const double GATE_REACH = 12;
static const Mouth* mouthOf(const char* id) { for (auto& m : MOUTHS) if (!strcmp(m.id, id)) return &m; return 0; }
struct Gate { std::string bin; const char* mat; }; static std::map<std::string, Gate> gates;      // a gate cabinet, and the bin it belongs to
struct Mat { const char* post; const char* id; double t, usd; const char* name; }; static const Mat MATS[] = { { "stl_ch_gravel", "gravel", 1.7, 45, "gravel" }, { "stl_ch_sand", "sand", 1.6, 35, "sand" }, { "stl_ch_rock", "rock", 1.8, 90, "rock" }, { "stl_ch_dirt", "dirt", 1.5, 15, "dirt" }, { "stl_ch_soil", "topsoil", 1.3, 15, "topsoil" }, { "stl_ch_iron", "ironstone", 2.6, 300, "iron ore" } };      // the same numbers as in loads.toml: s/round.py writes it
static double allOf(const Bin& b) { double t = b.m3; for (auto& r : b.rest) t += r.second; return t; }
static bool bigGate(const char* post) { return !strncmp(post, "stl_cx_", 7); }
static const Mat* matOf(const char* post) { if (strncmp(post, "stl_ch_", 7) && !bigGate(post)) return 0; for (auto& m : MATS) if (!strcmp(m.post + 7, post + 7)) return &m; return 0; }
static double shiftLoads, shiftTonnes, shiftM3, shiftUsd;      // since the last look; Shift() adds them to the boards
struct Scale { double at[3], m3, t, last, best; int state, same, silent; bool counted; std::string what; };      // state: 0 empty, 1 something without a load bed, 2 weighing, 3 no way to weigh, 4 weighed
static std::map<std::string, Scale> scales; static SRWLOCK scaleLock = SRWLOCK_INIT;
static const double BOARD_REACH = 15;
struct Lamp { double loc[3], to[3], half[3], angle, rate; };    // a part of the model, and where, how large, how turned and how fast flashing it shows
static void Lamps(const Stand& s, bool power, std::vector<Lamp>& L); static double goalOf(const std::string& scale);
static std::map<std::string, DWORD> gives;                     // bins, and when something last fell out of them
static int placedN;                                            // how many of all[] are there now: what lies behind them is old and must not be read
static bool isBoom(const std::string& n); static int boomMode(const std::string& n);      // load.h
static double weightOf(const std::string& w) {                 // t in a m3 of loose material
    static const struct { const char* id; double t; } W[] = { { "asphalt", 2.4 }, { "concrete", 2.4 }, { "gravel", 1.7 }, { "topsoil", 1.3 }, { "sand", 1.6 }, { "dirt", 1.5 }, { "clay", 1.7 }, { "duff", 0.6 }, { "moraine", 1.8 }, { "rock", 1.8 }, { "iron", 2.6 }, { "ore", 2.4 }, { "quartz", 1.8 }, { "azurite", 2.2 }, { "snow", 0.4 }, { "ice", 0.9 } };
    for (auto& q : W) if (w.find(q.id) != std::string::npos) return q.t; char v[16] = ""; ml->Setting(MOD, "scale_weight", v, sizeof v); const double k = atof(v); return k >= 0.1 && k <= 10 ? k : 1.6;
}
static double tonsOf(const Bin& b) { double t = b.m3 * weightOf(b.what); for (auto& r : b.rest) t += r.second * weightOf(r.first); return t; }
static void Weighed(double x, double z, int state, double m3, const char* what) {
    AcquireSRWLockExclusive(&scaleLock); Scale* s = 0; std::string who; for (auto& q : scales) if (hypot(q.second.at[0] - x, q.second.at[2] - z) < 0.5) s = &q.second, who = q.first;
    if (s && std::isfinite(m3)) {
        s->silent = 0; std::string w = what ? what : ""; for (char& c : w) c = (char)tolower(c); if (!w.compare(0, 4, "the ")) w.erase(0, 4);
        if (state != 2) { s->m3 = s->t = 0; s->last = -1; s->same = 0; s->state = state; if (state == 0) {      // it drove off: only now is the load all of it, a loader may have put more in
            if (s->counted) { const double g = goalOf(who); loadsWeighed++; tonnesWeighed += s->best; shiftLoads++; shiftTonnes += s->best; if (g > 0 && fabs(s->best - g) <= 0.05 * g) loadsExact++; ApiEvent("scale_load", who, s->what, s->best); ml->Log(MOD, "scale: a load of %.1f t%s%s, target %.0f t", s->best, s->what.empty() ? "" : " of ", s->what.c_str(), g); } s->counted = false; s->best = 0; } }
        else {
            m3 = std::min(999.0, std::max(0.0, m3)); s->same = s->last >= 0 && fabs(m3 - s->last) <= std::max(0.05, 0.02 * m3) ? s->same + 1 : 0; s->last = m3; if (s->state != 4 || s->same == 0 || fabs(m3 - s->m3) > std::max(0.05, 0.02 * m3)) s->m3 = m3;      // the board stands still once it has the weight
            s->what = w; s->t = s->m3 * weightOf(w); s->state = s->same >= 2 ? 4 : 2;
            if (s->state == 4) { s->counted = s->m3 > 0.2; s->best = s->t; }
        }
    }
    ReleaseSRWLockExclusive(&scaleLock);
}
static int LuaWeigh(void* L) { const MLLuau* l = ml->luau; const double x = l->checknumber(L, 1), z = l->checknumber(L, 2); const int st = l->checkinteger(L, 3); const double m3 = l->checknumber(L, 4); const char* w = l->checklstring(L, 5, 0); Weighed(x, z, st, m3, w); return 0; }
static void Scales() {                                         // once a second, on the host: which there are
    AcquireSRWLockExclusive(&scaleLock); std::map<std::string, bool> here;
    for (auto& s : stand) if (isScale(s.id)) { here[s.name] = true; auto q = scales.find(s.name); if (q == scales.end()) { Scale n = {}; n.last = -1; q = scales.insert({ s.name, n }).first; } memcpy(q->second.at, s.at, sizeof s.at); if (++q->second.silent > 15) q->second.state = 5; }
    for (auto it = scales.begin(); it != scales.end();) if (here.count(it->first)) ++it; else it = scales.erase(it);
    ReleaseSRWLockExclusive(&scaleLock);
}
static bool ScaleAt(const std::string& n, Scale* o) { AcquireSRWLockShared(&scaleLock); auto q = scales.find(n); const bool f = q != scales.end(); if (f) *o = q->second; ReleaseSRWLockShared(&scaleLock); return f; }
// the board: which bars of the digits are lit. x, y: the middle; half: half its size
static void Board(const Stand& s, const std::function<void(const double*, const double*, const double*)>& lit) {
    const Stand* sc = 0; double best = BOARD_REACH; for (auto& q : stand) if (isScale(q.id)) { const double d = offScale(q.id, q.at, q.yaw, s.at); if (d < best) best = d, sc = &q; }
    Scale v = {}; const bool ok = sc && ScaleAt(sc->name, &v) && v.state != 3 && v.state != 5;
    static const double SEG[7][4] = { { 0, .26, .11, .04 }, { .15, .13, .04, .10 }, { .15, -.13, .04, .10 }, { 0, -.26, .11, .04 }, { -.15, -.13, .04, .10 }, { -.15, .13, .04, .10 }, { 0, 0, .11, .04 } }; static const int ON[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    int k = 0; for (int r = 0; r < 2; r++) {
        const double y = r ? 2.86 : 3.96, X[4] = { -1.22, -0.74, -0.26, 0.36 }; const int n = (int)lround(std::min(999.9, std::max(0.0, r ? v.m3 : v.t)) * 10), dg[4] = { n / 1000, n / 100 % 10, n / 10 % 10, n % 10 };
        for (int d = 0; d < 4; d++) { int bars = !ok ? 0x40 : (d == 0 && n < 1000) || (d == 1 && n < 100) ? 0 : ON[dg[d]];
            for (int g = 0; g < 7; g++) if (bars >> g & 1) { const double loc[3] = { -1.04 + 0.16 * (k % 14), 2.62 + 0.25 * (k / 14), 0.02 }, to[3] = { X[d] + SEG[g][0], y + SEG[g][1], 0.148 }, half[3] = { SEG[g][2], SEG[g][3], 0.012 }; lit(loc, to, half); k++; } }
        if (ok) { const double loc[3] = { r ? 0.3 : -0.3, 4.42, 0.02 }, to[3] = { 0.05, y - 0.26, 0.148 }, half[3] = { 0.045, 0.045, 0.012 }; lit(loc, to, half); }
    }
    const double goal = sc ? goalOf(sc->name) : 0, r = goal > 0 ? v.t / goal : 0;
    if (ok && (v.state == 2 || v.state == 4) && !(r > 1.1 && GetTickCount() % 700 > 350)) { const double x = (goal > 0 ? r >= 0.97 && r <= 1.1 : v.state == 4) ? 0.55 : -0.55, loc[3] = { x, 4.94, 0.02 }, to[3] = { x, 4.94, 0.13 }, half[3] = { 0.16, 0.16, 0.015 }; lit(loc, to, half); }
}
static bool ScaleCard(const double* me, const char** title, char* state, size_t sn, char* hint, size_t hn) {
    for (int deck = 0; deck < 2; deck++) for (auto& s : stand) if (deck ? isScale(s.id) : !strcmp(s.id, "stl_scr")) {      // the board first: it stands close to the deck
        const double C = cos(s.yaw), S = sin(s.yaw), dx = me[0] - s.at[0], dz = me[2] - s.at[2]; if (fabs(me[1] - s.at[1]) > 6 || (deck ? fabs(dx * C - dz * S) > scaleX(s.id) + 1.7 || fabs(dx * S + dz * C) > scaleZ(s.id) + 3.5 : hypot(dx, dz) > 2.2)) continue;
        if (!deck) { *title = "Scale board"; bool near_ = false; for (auto& q : stand) near_ |= isScale(q.id) && offScale(q.id, q.at, q.yaw, s.at) < BOARD_REACH; bool wired = false, on = false; for (auto& q : nodes) if (q.name == s.name) wired = q.wired, on = q.on; snprintf(state, sn, !wired ? "Not wired: set a wooden line pole within 40 m" : !on ? "No power on its line" : near_ ? "On" : "No truck scale within 15 m"); return true; }
        *title = "Truck scale"; Scale v = {}; if (!ScaleAt(s.name, &v)) { snprintf(state, sn, shared || isHost ? "Getting ready" : "The host's game does the weighing"); return true; }
        if (v.state == 3) snprintf(state, sn, "Cannot weigh: needs CZ Chantier Autoroute, part of the CZ pack"); else if (v.state == 5) snprintf(state, sn, "Its script does not answer. See modloader.log"); else if (v.state == 0) snprintf(state, sn, "Empty. Drive on and stop"); else if (v.state == 1) snprintf(state, sn, "No load bed found. Stop in the middle of the deck");
        else snprintf(state, sn, "%s%.1f t, %.1f m3%s%s", v.state == 4 ? "" : "Weighing: ", v.t, v.m3, v.what.empty() ? "" : " of ", v.what.substr(0, 40).c_str());
        snprintf(hint, hn, "%.0f load%s so far, %.0f t", loadsWeighed, loadsWeighed == 1 ? "" : "s", tonnesWeighed); return true;
    }
    return false;
}

static int LuaNote(void* L) { const char* t = ml->luau->checklstring ? ml->luau->checklstring(L, 1, 0) : ""; static int said; if (said++ < 20) ml->Log(MOD, "%.160s", t); return 0; }
