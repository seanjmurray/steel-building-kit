// What people set on the site: message boards, dispatch boards, the tonnage of a scale, beacons. Each keeps one line of text, its payload.
#include "panel.h"
#include "plan_layout.h"
static bool PlanCard(const std::string& n, const std::string& pay, char* title, size_t nt, char* state, size_t ns, char* hint, size_t nh);
static std::map<std::string, std::string> dev; static bool devDirty; static std::map<std::string, char> devKind; static std::map<std::string, std::array<double, 3>> devAt;
struct Sign { std::string line[3]; int arrow; }; static std::map<std::string, Sign> signs;      // what a dispatch board shows; arrow: eighths of a turn from ahead, to the right; -1 none
struct Spot { std::string name, label; int key; double at[3]; char kind; }; static std::vector<Spot> places;      // kind: t tip, b fuel bunker, s scale, p heap, or nothing to tell
static PanelView panel; static SRWLOCK panelLock = SRWLOCK_INIT; static DWORD panelSeen; static double panelAt[3];
static char kindOf(const char* id) { return !strcmp(id, "stl_msg") ? 'M' : !strcmp(id, "stl_dsp") ? 'D' : isScale(id) ? 'S' : !strcmp(id, "stl_bcn") || !strcmp(id, "stl_bcn_p") ? 'B' : !strcmp(id, "stl_loc") ? 'P' : loLegs(id) || !strcmp(id, "stl_bin") || !strcmp(id, "stl_stkb") ? 'L' : !strncmp(id, "stl_ch_", 7) ? 'G' : !strcmp(id, "stl_shf") ? 'H' : !strcmp(id, "stl_plan") ? 'N' : 0; }
static const char* usualOf(char k) { return k == 'M' ? "0~SLOW DOWN~TRUCKS~CROSSING" : k == 'D' ? "0~0~" : k == 'S' || k == 'L' ? "0" : k == 'H' ? "0~0~0~0~0" : k == 'P' ? "0~SITE" : k == 'N' ? "0~2~1~1~0~1~1~1" : "0~0"; }
static std::string CleanText(const std::string& s, size_t most, bool live) { std::string o; for (char c : s) { bool ok = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || strchr(" .:!?-+/%'<>=", c) != 0; if (live) for (auto& l : LIVE) ok |= l.c == c; if (ok && c && o.size() < most) o += c; } return o; }
static std::string CleanDev(char k, const std::string& s) {     // whatever comes in, only what can be shown stays
    auto num = [](const std::string& t, int lo, int hi) { return std::to_string(std::min(hi, std::max(lo, atoi(t.c_str())))); };
    if (k == 'M') { auto f = Fields(s, 4); f[0] = num(f[0], 0, 1); for (int j = 1; j < 4; j++) f[j] = CleanText(f[j], MSG_LONG, true); return Joined(f); }
    if (k == 'D') { auto f = Fields(s, 3); f[0] = num(f[0], 0, 4); f[1] = num(f[1], 0, 1000000); f[2] = CleanText(f[2], DSP_LONG, false); return Joined(f); }
    if (k == 'P') { auto f = Fields(s, 2); f[0] = num(f[0], 0, 5); f[1] = CleanText(f[1], DSP_LONG, false); return Joined(f); }
    if (k == 'L') { const size_t c = s.find('~'); const int m = c == std::string::npos ? 0 : atoi(s.c_str() + c + 1); return num(s, 0, 400) + (m >= 1 && m <= 3 ? "~" + std::to_string(m) : ""); } if (k == 'H') { auto f = Fields(s, 5); for (auto& t : f) { const double v = atof(t.c_str()); char b[32]; snprintf(b, sizeof b, "%.2f", v > -1e9 && v < 1e9 ? v : 0.0); t = b; } return Joined(f); }
    if (k == 'N') return PlanText(PlanOf(Fields(s, 10))); if (k == 'S') return num(s, 0, 500); if (k == 'G') return "0"; auto f = Fields(s, 2); f[0] = num(f[0], 0, 4); f[1] = num(f[1], 0, 4); return Joined(f);
}
static double goalOf(const std::string& scale) { auto d = dev.find(scale); return d == dev.end() ? 0 : atof(d->second.c_str()); }
static bool EditDev(const std::string& n, const std::string& p) { auto k = devKind.find(n); if (k == devKind.end()) return false; const std::string c = CleanDev(k->second, k->second == 'H' ? usualOf('H') : p);      // a shift board can only be started again
    if (dev[n] != c) dev[n] = c, devDirty = true; return true; }
static void SetDev(const std::string& n, const std::string& p) { if (isHost) EditDev(n, p); else { auto k = devKind.find(n); if (k == devKind.end()) return; const std::string c = CleanDev(k->second, p); if (!link_.Ask("E " + n + " " + c)) ml->Toast("The host's game does not answer"); else dev[n] = c; } }
// kept as name@x.z:payload, a comma between them; those of other saves are left alone, the oldest go first when it gets long
static bool OneDev(const std::string& t, std::string* n, int* x, int* z, std::string* p) { const size_t a = t.rfind('@'); if (a == std::string::npos) return false; const size_t c = t.find(':', a); if (c == std::string::npos || sscanf(t.c_str() + a + 1, "%d.%d", x, z) != 2) return false; *n = t.substr(0, a); *p = t.substr(c + 1); for (char& q : *p) if (q == '_') q = ' '; return true; }
static std::vector<std::string> DevList() { std::vector<std::string> o; const std::string s = LongGet(ml, MOD, "boards"); size_t a = 0; while (a < s.size()) { size_t b = s.find(',', a); if (b == std::string::npos) b = s.size(); if (b > a) o.push_back(s.substr(a, b - a)); a = b + 1; } return o; }
static void KeepDevs() {
    if (!devDirty) return; devDirty = false; std::vector<std::string> keep; size_t len = 0;
    for (auto& t : DevList()) { std::string n, p; int x, z; if (!OneDev(t, &n, &x, &z, &p)) continue; auto d = devAt.find(n); if (d != devAt.end() && hypot(x - d->second[0], z - d->second[2]) < 6) continue; keep.push_back(t); }
    for (auto& d : dev) { auto a = devAt.find(d.first); auto k = devKind.find(d.first); if (a == devAt.end() || k == devKind.end() || d.second == usualOf(k->second)) continue; char b[64]; snprintf(b, sizeof b, "@%d.%d:", (int)lround(a->second[0]), (int)lround(a->second[2])); std::string p = d.second; for (char& q : p) if (q == ' ') q = '_'; keep.push_back(d.first + b + p); }
    size_t from = keep.size(); while (from > 0 && len + keep[from - 1].size() + 1 < 17000) len += keep[--from].size() + 1;
    std::string o; for (size_t k = from; k < keep.size(); k++) o += (o.empty() ? "" : ",") + keep[k]; LongSet(ml, MOD, "boards", o.empty() ? "none" : o);
}
static void Devs(int n) {                                       // once a second, in every game: which there are, what they are set to, where trucks can go
    std::map<std::string, char> K; std::map<std::string, std::array<double, 3>> A; std::vector<std::string> list; bool read = false;
    for (int i = 0; i < n; i++) if (const char k = all[i].moving ? 0 : kindOf(all[i].id)) {
        const std::string name = all[i].name; K[name] = k; A[name] = { all[i].at[0], all[i].at[1], all[i].at[2] };
        if (isHost) { auto was = devAt.find(name); if (was != devAt.end() && hypot(was->second[0] - all[i].at[0], was->second[2] - all[i].at[2]) > 1) devDirty = true; }
        if (!isHost || dev.count(name)) continue; if (!read) list = DevList(), read = true; dev[name] = usualOf(k);
        for (auto& t : list) { std::string m, p; int x, z; if (OneDev(t, &m, &x, &z, &p) && m == name && hypot(x - all[i].at[0], z - all[i].at[2]) < 6) dev[name] = CleanDev(k, p); }
    }
    devKind.swap(K); for (auto& a : A) devAt[a.first] = a.second;
    if (isHost) for (auto it = devAt.begin(); it != devAt.end();) { if (A.count(it->first)) { ++it; continue; } bool held = false; for (int i = 0; i < n; i++) held |= it->first == all[i].name; if (held) { ++it; continue; } dev.erase(it->first); it = devAt.erase(it); }
    static const struct { const char* id; const char* label; char kind; } P[] = { { "stl_dump", "TIP", 't' }, { "stl_feed", "FEED", 't' }, { "stl_bunker", "BUNKER", 'b' }, { "stl_scale", "SCALE", 's' }, { "stl_scale2", "BIG SCALE", 's' }, { "stl_stkb", "HEAP", 'p' }, { "stl_stk", "PILE", 'p' }, { "stl_odep_f", "DEPOT", 0 }, { "stl_orack_f", "OIL RACK", 0 }, { "stl_load_f", "COAL", 0 }, { "stl_fab_f", "WORKSHOP", 0 }, { "stl_cast_f", "PRECAST", 0 }, { "stl_mill_f", "STEELWORK", 0 }, { "stl_tp_base", "POWER", 0 }, { "stl_chip_f", "LOGS", 0 }, { "stl_office", "OFFICE", 0 }, { "stl_lo_l", "LOADOUT", 'o' }, { "stl_lo2_l", "BIG LOAD", 'o' }, { "stl_loc", "", 0 } };
    std::vector<Spot> L; for (auto& p : P) { const size_t from = L.size(); for (int i = 0; i < n; i++) if (!all[i].moving && !strcmp(all[i].id, p.id)) { Spot q; q.name = all[i].name; q.key = std::max(2, hash_(q.name)); q.kind = p.kind; memcpy(q.at, all[i].at, sizeof q.at); L.push_back(q); }
        std::sort(L.begin() + from, L.end(), [](const Spot& a, const Spot& b) { return a.name.size() != b.name.size() ? a.name.size() < b.name.size() : a.name < b.name; }); for (size_t k = from; k < L.size(); k++) L[k].label = p.label + (L.size() - from > 1 ? " " + std::to_string(k - from + 1) : std::string()); }
    std::map<std::string, int> times, seen; for (auto& q : L) if (q.label.empty() || q.label[0] == ' ') { auto d = dev.find(q.name); const std::string t = d == dev.end() ? "SITE" : Fields(d->second, 2)[1]; q.label = t.find_first_not_of(' ') == std::string::npos ? "SITE" : t; q.kind = 'n'; times[q.label]++; }
    for (auto& q : L) if (q.kind == 'n' && times[q.label] > 1) { const std::string t = q.label; q.label += " " + std::to_string(++seen[t]); }
    places.swap(L);
}
static std::string statusOf(const Spot& p) {
    if (p.kind == 's') { Scale v = {}; return !ScaleAt(p.name, &v) || v.state == 3 || v.state == 5 ? "" : v.state == 0 ? "FREE" : "BUSY"; }
    if (p.kind == 't' || p.kind == 'b') { auto b = bunkers.find(p.name); if (b == bunkers.end() || !b->second.heard) return ""; if (p.kind == 't' && !b->second.ends) return "CLOSED"; return b->second.m3 > (b->second.big ? 90 : 40) ? "FULL" : "OPEN"; }
    if (p.kind == 'o') { auto b = bins.find(p.name); return b == bins.end() ? "" : b->second.st ? "BUSY" : allOf(b->second) < 2 ? "EMPTY" : "READY"; }
    return "";
}
static void Dispatch() {                                       // on the host, once a second
    signs.clear(); for (auto& s : stand) if (!strcmp(s.id, "stl_dsp")) {
        auto d = dev.find(s.name); const auto f = Fields(d == dev.end() ? usualOf('D') : d->second, 3); const int way = atoi(f[0].c_str()), to = atoi(f[1].c_str()); Sign g; g.arrow = way == 1 ? 6 : way == 2 ? 2 : way == 3 ? 0 : way == 4 ? 4 : -1;
        const Spot* p = 0; if (to == 0) { double best = 1e9; for (auto& q : places) if (q.kind == 't') { auto b = bunkers.find(q.name); const double m = b == bunkers.end() ? 1e6 : b->second.m3 + (b->second.ends ? 0 : 1e4) + flat(q.at, s.at) / 10;      // an empty one far off is no help: 100 m count as 10 m3
            if (m < best) best = m, p = &q; } } else for (auto& q : places) if (q.key == to) p = &q;
        if (to == 1) { g.line[1] = f[2]; if (g.arrow < 0) g.arrow = 0; }
        else if (!p) { g.line[0] = to ? "GONE" : "NO TIP"; g.line[1] = to ? "" : "YET"; }
        else {
            const double dx = p->at[0] - s.at[0], dz = p->at[2] - s.at[2], C = cos(s.yaw), S = sin(s.yaw), right = dx * C - dz * S, ahead = -(dx * S + dz * C); char b[24];      // the driver looks at the board: ahead is behind it
            if (g.arrow < 0) g.arrow = ((int)lround(atan2(right, ahead) / (PI / 4)) + 8) % 8; const double m = hypot(dx, dz); snprintf(b, sizeof b, m < 995 ? "%.0f M" : "%.1f KM", m < 995 ? std::max(10.0, 10 * floor(m / 10 + 0.5)) : m / 1000); g.line[0] = f[2].empty() ? p->label : f[2]; g.line[1] = b; g.line[2] = statusOf(*p);
        }
        for (auto& l : g.line) l = CleanText(l, DSP_LONG, false); signs[s.name] = g;
    }
}
// ---- the light bars. A stroke font: each letter a few lines on a grid of 4 by 6, two digits a point
static const char* strokes(char c) {
    switch (c) { case 'A': return "0026 2640 1232"; case 'B': return "0006 0635 3503 0341 4100"; case 'C': return "4606 0600 0040"; case 'D': return "0006 0626 2643 4320 2000"; case 'E': return "0006 0646 0333 0040"; case 'F': return "0006 0646 0333"; case 'G': return "4606 0600 0040 4043 4323"; case 'H': return "0006 4046 0343"; case 'I': return "2026"; case 'J': return "4640 4000 0002"; case 'K': return "0006 0346 0340"; case 'L': return "0600 0040"; case 'M': return "0006 0623 2346 4640"; case 'N': return "0006 0640 4046";
    case 'O': case '0': return "0006 0646 4640 4000"; case 'P': return "0006 0646 4643 4303"; case 'Q': return "0006 0646 4640 4000 2240"; case 'R': return "0006 0646 4643 4303 2340"; case 'S': case '5': return "4606 0603 0343 4340 4000"; case 'T': return "0646 2620"; case 'U': return "0600 0040 4046"; case 'V': return "0620 2046"; case 'W': return "0610 1023 2330 3046"; case 'X': return "0640 0046"; case 'Y': return "0623 4623 2320"; case 'Z': return "0646 4600 0040";
    case '1': return "1526 2620"; case '2': return "0646 4643 4303 0300 0040"; case '3': return "0646 4640 4000 0343"; case '4': return "0603 0343 4640"; case '6': return "4606 0600 0040 4043 4303"; case '7': return "0646 4620"; case '8': return "0006 0646 4640 4000 0343"; case '9': return "4303 0306 0646 4640 4000";
    case '.': return "2021"; case ':': return "2122 2425"; case '!': return "2622 2021"; case '?': return "0646 4643 4323 2322 2021"; case '-': return "0343"; case '+': return "0343 2125"; case '/': return "0046"; case '%': return "0046 0605 4140"; case '\'': return "2624"; case '<': return "4503 0341"; case '>': return "0543 4301"; case '=': return "0242 0444"; }
    return "";
}
struct Pool { std::vector<Lamp>* out; double x0, y0; int across, most, used; double step = 0.16, z = 0.02; bool back = false; double size = 1; };
static void Stroke(Pool& p, double x0, double y0, double x1, double y1, double thick, double rate) { if (p.used >= p.most) return; const int k = p.used++; const double L = hypot(x1 - x0, y1 - y0); p.out->push_back(Lamp{ { p.x0 + p.step * (k % p.across), p.y0 + 0.25 * (k / p.across), p.z }, { (p.back ? -1 : 1) * (x0 + x1) / 2, (y0 + y1) / 2, p.back ? -0.148 : 0.148 }, { L / 2 + thick, thick, 0.012 }, p.back ? atan2(y1 - y0, x0 - x1) : atan2(y1 - y0, x1 - x0), rate }); }
static void Write(Pool& p, const std::string& t, double x, double y, double rate) { for (char c : t) { const char* s = strokes(c); const double g = p.size; for (; s[0] && s[1] && s[2] && s[3]; s += s[4] ? 5 : 4) Stroke(p, x + g * ((s[0] - '0') * 0.07 - 0.14), y + g * ((s[1] - '0') * 0.085 - 0.255), x + g * ((s[2] - '0') * 0.07 - 0.14), y + g * ((s[3] - '0') * 0.085 - 0.255), 0.026 * g, rate); x += 0.4 * g; } }
static const Stand* scaleBy(const double* at, double reach, Scale* v) { const Stand* o = 0; double best = reach; for (auto& q : stand) if (isScale(q.id)) { const double d = offScale(q.id, q.at, q.yaw, at); if (d < best) best = d, o = &q; } if (o && !ScaleAt(o->name, v)) o = 0; return o; }
static std::string Said(const std::string& t, const double* at) { Scale v = {}; const Stand* s = scaleBy(at, 60, &v); std::string o; char b[24]; for (char c : t) { b[0] = c; b[1] = 0; if (c == 'w' || c == 'm' || c == 'g') { if (!s) snprintf(b, sizeof b, "-"); else snprintf(b, sizeof b, c == 'g' ? "%.0f" : "%.1f", c == 'g' ? goalOf(s->name) : c == 'w' ? v.t : v.m3); } else if (c == 'n') snprintf(b, sizeof b, "%.0f", loadsWeighed); else if (c == 'p') snprintf(b, sizeof b, "%.1f", now_.wind + now_.solar + now_.hydro + now_.steam + now_.genset); o += b; } return o.substr(0, MSG_LONG); }
static bool runsNear(const double* at) { for (auto& q : nodes) if (q.user && q.on && flat(q.at, at) < 25 && !light(q) && strcmp(q.user->id, "stl_msg") && strcmp(q.user->id, "stl_dsp") && strcmp(q.user->id, "stl_scr") && strcmp(q.user->id, "stl_sig") && strcmp(q.user->id, "stl_shf")) return true; return false; }
static int stageOf(const Scale& v, double goal) { if (v.state != 2 && v.state != 4) return 0; if (goal <= 0) return v.state == 4 ? 3 : 1; const double r = v.t / goal; return r < 0.9 ? 1 : r < 0.97 ? 2 : r <= 1.1 ? 4 : 5; }      // 1 loading, 2 nearly, 3 weighed, 4 there, 5 too much
static std::vector<std::string> ShiftLines(const std::string& pay);
static void Digits(std::vector<Lamp>& L, double shown_, bool ok, int st) {      // the four digits of the loader signal and its lamps
    static const int ON[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F }; static const double SEG[7][4] = { { -.11, .26, .11, .26 }, { .15, .03, .15, .23 }, { .15, -.23, .15, -.03 }, { -.11, -.26, .11, -.26 }, { -.15, -.23, -.15, -.03 }, { -.15, .03, -.15, .23 }, { -.11, 0, .11, 0 } }, X[4] = { -0.86, -0.46, -0.06, 0.42 };
    const int n = (int)lround(std::min(999.9, shown_) * 10), dg[4] = { n / 1000, n / 100 % 10, n / 10 % 10, n % 10 }; Pool p = { &L, -0.88, 3.45, 12, 28, 0 };
    for (int k = 0; k < 4; k++) { const int bars = !ok ? 0x40 : (k == 0 && n < 1000) || (k == 1 && n < 100) ? 0 : ON[dg[k]]; for (int g = 0; g < 7; g++) if (bars >> g & 1) Stroke(p, X[k] + SEG[g][0], 3.75 + SEG[g][1], X[k] + SEG[g][2], 3.75 + SEG[g][3], 0.032, st == 5 ? 2 : 0); }
    if (ok) L.push_back(Lamp{ { 0.88, 3.95, 0.02 }, { 0.18, 3.49, 0.148 }, { 0.035, 0.035, 0.012 }, 0, 0 });
    if (st) { const int k = st >= 5 ? 2 : st >= 3 ? 0 : 1; L.push_back(Lamp{ { 0, 3.45 + 0.25 * k, -0.06 }, { 0, 4.62 + 0.36 * k, 0 }, { st == 1 || st == 3 ? 0.165 : 0.2, 0.125, st == 1 || st == 3 ? 0.165 : 0.2 }, 0, st == 2 ? 1.2 : st == 4 ? 2.2 : st == 5 ? 3 : 0 }); }
}
static void Lamps(const Stand& s, bool power, std::vector<Lamp>& L) {
    auto d = dev.find(s.name);
    if (!strcmp(s.id, "stl_msg") && power) {
        const auto f = Fields(d == dev.end() ? usualOf('M') : d->second, 4); Pool p = { &L, -2.4, 2.25, 30, 150, 0 }; for (int k = 0; k < 3; k++) { const std::string t = Said(f[1 + k], s.at); Write(p, t, -0.2 * ((double)t.size() - 1), 3.97 - 0.77 * k, f[0] == "1" ? 0.8 : 0); }
    } else if (!strcmp(s.id, "stl_dsp") && power) {
        auto g = signs.find(s.name); if (g == signs.end()) return; Pool p = { &L, -2.4, 2.25, 30, 150, 0 }; const Sign& q = g->second;
        if (q.arrow >= 0) { const double a = q.arrow * PI / 4, ux = sin(a), uy = cos(a), cx = -1.87, cy = 3.2, R = 0.52; auto at = [&](double u, double v, double* o) { o[0] = cx + ux * u + uy * v; o[1] = cy + uy * u - ux * v; }; double t[2], b[2], l[2], r[2]; at(R, 0, t); at(-R, 0, b); at(R - 0.38, -0.38, l); at(R - 0.38, 0.38, r); Stroke(p, b[0], b[1], t[0], t[1], 0.06, 0); Stroke(p, l[0], l[1], t[0], t[1], 0.06, 0); Stroke(p, r[0], r[1], t[0], t[1], 0.06, 0); }
        for (int k = 0; k < 3; k++) Write(p, q.line[k], -0.86, 3.97 - 0.77 * k, k == 2 && (q.line[2] == "FULL" || q.line[2] == "CLOSED") ? 1.2 : 0);
    } else if (!strcmp(s.id, "stl_sig") && power) {
        Scale v = {}; const Stand* sc = scaleBy(s.at, BOARD_REACH, &v); const bool ok = sc && v.state != 3 && v.state != 5; const double goal = sc ? goalOf(sc->name) : 0; const int st = ok ? stageOf(v, goal) : 0;
        Digits(L, goal > 0 ? fabs(goal - v.t) : v.t, ok, st);
    } else if (loLegs(s.id) && power) {           // the same board on the front of a loadout: what is in the box, or in the bin when none stands there
        auto b = bins.find(s.name); if (b == bins.end()) return; const Bin& q = b->second; const size_t from = L.size(); Digits(L, q.st ? q.t : tonsOf(q), true, q.st == 1 ? 2 : q.st == 2 ? 4 : q.st == 3 ? 5 : 0); static const double OFFS[2][3] = { { 0, 3.35, 3.35 }, { 0, 6.65, 5.35 } }; const double* OFF = OFFS[!strcmp(s.id, "stl_lo2_l")]; for (size_t k = from; k < L.size(); k++) for (int j = 0; j < 3; j++) L[k].loc[j] += OFF[j], L[k].to[j] += OFF[j];
    } else if (!strcmp(s.id, "stl_shf") && power) {
        const auto t = ShiftLines(d == dev.end() ? usualOf('H') : d->second); static const char* const NAME[5] = { "SHIFT", "LOADS", "TONNES", "BELT M3", "EARNED" }; Pool p = { &L, -2.4, 2.2, 30, 240, 0 }; p.size = 0.8;
        for (int k = 0; k < 5; k++) { const double y = k ? 5.25 - 0.66 * k : 5.38; const std::string v = (k == 4 && t[4][0] != '-' ? "+" : "") + t[k]; Write(p, NAME[k], -2.25, y, 0); Write(p, v, 2.25 - 0.32 * ((double)v.size() - 1), y, 0); }
    } else if (kindOf(s.id) == 'P') {
        const auto f = Fields(d == dev.end() ? usualOf('P') : d->second, 2); Pool p = { &L, -1.8, 2.72, 46, 138, 0 }; p.step = 0.08; p.z = 0; for (int b = 0; b < 2; b++) { p.back = b != 0; Write(p, f[1], -0.2 * ((double)f[1].size() - 1), 3.0, 0); }
        const int c = atoi(f[0].c_str()); if (c >= 0 && c < 5) L.push_back(Lamp{ { c == 2 ? 0 : -0.10 + 0.05 * c, 3.58, c == 2 ? 0 : c % 2 ? 0.07 : -0.07 }, { 0, 3.80, 0 }, { 0.135, 0.138, 0.135 }, 0, 0.9 });
    } else if (kindOf(s.id) == 'B') {
        const auto f = Fields(d == dev.end() ? usualOf('B') : d->second, 2); const int c = atoi(f[0].c_str()), w = atoi(f[1].c_str()); Scale v = {}; const Stand* sc = w == 2 || w == 3 ? scaleBy(s.at, 25, &v) : 0; const bool on = w == 0 || (w == 1 && runsNear(s.at)) || (w == 2 && sc && (v.state == 2 || v.state == 4)) || (w == 3 && sc && goalOf(sc->name) > 0 && stageOf(v, goalOf(sc->name)) >= 4); if (!on || c < 0 || c > 4) return;
        const double y = !strcmp(s.id, "stl_bcn") ? 0.10 : 3.0; L.push_back(Lamp{ { c == 2 ? 0 : -0.10 + 0.05 * c, y + 0.08, c == 2 ? 0 : c % 2 ? 0.07 : -0.07 }, { 0, y + 0.30, 0 }, { 0.135, 0.138, 0.135 }, 0, 1.3 });
    }
}
// ---- the cards and the window
static std::set<std::string> bigDev;                            // the large bin and the large scale: their card reaches further
static bool DevCard(uintptr_t site, const double* me, bool take, DWORD now) {
    (void)site; bigDev.clear(); for (auto& s : stand) if (!strcmp(s.id, "stl_lo2_l") || !strcmp(s.id, "stl_scale2")) bigDev.insert(s.name); const std::string* best = 0; double d = 1e9; for (auto& k : devKind) { auto a = devAt.find(k.first); if (a == devAt.end() || (k.second == 'L' && !bins.count(k.first) && !isBoom(k.first)) || fabs(a->second[1] - me[1]) > (k.second == 'L' ? 12 : 5)) continue; const double x = hypot(a->second[0] - me[0], a->second[2] - me[2]), wide_ = bigDev.count(k.first) != 0, r = k.second == 'S' ? wide_ ? 14.0 : 7.0 : k.second == 'L' && wide_ ? 10.5 : k.second == 'B' ? 2 : k.second == 'P' ? 3.5 : k.second == 'L' ? 6.5 : k.second == 'G' ? 2.5 : 5; if (x < r && x < d) d = x, best = &k.first; }
    { AcquireSRWLockExclusive(&panelLock); std::string n, p; const bool far_ = panel.open && (hypot(me[0] - panelAt[0], me[2] - panelAt[2]) > 12 || !devKind.count(panel.name)); if (panel.open && panel.changed) { panel.changed = false; n = panel.name; p = panel.payload; } if (panel.open && (panel.closed || far_ || take)) { panel.open = false; take = false; ml->FreeMouse(MOD, 0); } const bool open = panel.open; ReleaseSRWLockExclusive(&panelLock); if (!n.empty()) SetDev(n, p); if (open) return true; }
    if (!best) return false; static std::string viaGate; bool lone = false; if (devKind[*best] == 'G') { auto q = gates.find(*best); if (q != gates.end() && !q->second.bin.empty() && bins.count(q->second.bin)) viaGate = q->second.bin, best = &viaGate; else lone = true; }      // a cabinet speaks for its bin
    if (lone) { static char t_[96]; MLCard c; memset(&c, 0, sizeof c); auto q = gates.find(*best); snprintf(t_, sizeof t_, "Gate cabinet: %s", q == gates.end() ? "" : q->second.mat); c.title = t_; bool large = false; for (int i_ = 0; i_ < placedN && !large; i_++) { if (*best == all[i_].name) { large = bigGate(all[i_].id); break; } } c.state = large ? "Set it down within 18 m of a large loadout bin" : "Set it down within 12 m of a loadout bin, surge bin or large stacker"; c.hint = "It goes to its place by itself"; ml->Card(&c); return true; }
    const char k = devKind[*best]; if (k == 'S') { bool board = false; for (auto& s : stand) board |= !strcmp(s.id, "stl_scr") && flat(s.at, me) < 2.2; if (board) return false; }
    static char state[112], hint[96], key[16]; MLCard c; memset(&c, 0, sizeof c); state[0] = hint[0] = 0; auto v = dev.find(*best); const std::string pay = v == dev.end() ? usualOf(k) : v->second; const char* title = 0; const bool know = isHost || shared;
    if (k == 'L') { bool lo = false, there = false, boom = false; for (auto& s : stand) if (s.name == *best) there = true, lo = loLegs(s.id); title = lo || !there ? "Loadout bin" : "Surge bin"; for (auto& s : stand) if (s.name == *best && !strcmp(s.id, "stl_stkb")) boom = true, title = "Large stacker"; auto q = bins.find(*best); snprintf(state, sizeof state, "%s", !there ? "Bolt it first" : boom && isHost && !runs_(*best) ? noPower(*best).c_str() : q == bins.end() ? boom ? boomMode(*best) == 3 ? "Heaps what the belt brings" : "Heaps, until a truck is under its boom" : "Getting ready" : q->second.say.c_str()); const double g = atof(pay.c_str()); if (g > 0) snprintf(hint, sizeof hint, "Gives each truck %.0f t", g); else snprintf(hint, sizeof hint, "Fills each truck to the rim"); if (boom) { const int m = boomMode(*best); if (m == 3) snprintf(hint, sizeof hint, "Set to: heap only"); else { const std::string h = hint; snprintf(hint, sizeof hint, "%s. %s", m == 2 ? "Set to: trucks only" : "Set to: trucks, then heap", h.c_str()); } } }
    else if (k == 'N') { static char t_[64]; PlanCard(*best, pay, t_, sizeof t_, state, sizeof state, hint, sizeof hint); title = t_; }
    else if (k == 'S') { if (!ScaleCard(me, &title, state, sizeof state, hint, sizeof hint)) title = "Truck scale"; const double g = atof(pay.c_str()); if (g > 0) { const size_t m = strlen(state); snprintf(state + m, sizeof state - m, ". Target %.0f t", g); } }
    else { bool wired = true, on = true, up = k == 'B' || k == 'P'; if (!up) { wired = on = false; for (auto& q : nodes) if (q.name == *best) wired = q.wired, on = q.on, up = true; } title = k == 'M' ? "Message board" : k == 'D' ? "Dispatch board" : k == 'P' ? "Location" : k == 'H' ? "Shift board" : "Beacon";
        if (!up) snprintf(state, sizeof state, "Bolt it to its base first"); else if (!wired) snprintf(state, sizeof state, "Not wired: set a wooden line pole within 40 m"); else if (!on) snprintf(state, sizeof state, "No power on its line");
        else if (k == 'M') { const auto f = Fields(pay, 4); const double* at = devAt[*best].data(); snprintf(state, sizeof state, "%s / %s / %s", Said(f[1], at).c_str(), Said(f[2], at).c_str(), Said(f[3], at).c_str()); }
        else if (k == 'D') { auto g = signs.find(*best); if (g != signs.end()) snprintf(state, sizeof state, "%s %s %s", g->second.line[0].c_str(), g->second.line[1].c_str(), g->second.line[2].c_str()); else snprintf(state, sizeof state, "Getting ready"); }
        else if (k == 'H') { const auto t = ShiftLines(pay); snprintf(state, sizeof state, "%s h: %s loads, %s t, %s m3 on belts, $%s", t[0].c_str(), t[1].c_str(), t[2].c_str(), t[3].c_str(), t[4].c_str()); }
        else if (k == 'P') { const auto f = Fields(pay, 2); snprintf(state, sizeof state, "%s", f[1].empty() ? "No name yet" : f[1].c_str()); snprintf(hint, sizeof hint, "Dispatch boards can send trucks here"); }
        else { const auto f = Fields(pay, 2); snprintf(state, sizeof state, "%s. Flashes: %s", COLOURS[atoi(f[0].c_str())], WHENS[atoi(f[1].c_str())]); } }
    c.title = title; c.state = state; const bool may = know && mine() >= 1; if (!know) snprintf(hint, sizeof hint, "The host's game keeps what it shows"); else if (!may) snprintf(hint, sizeof hint, "The host has not let you set it"); if (hint[0]) c.hint = hint;
    if (may) { ml->KeyName(MOD, "take", key, sizeof key); c.keys = 1; c.key[0] = key; c.what[0] = k == 'M' ? "Write on it" : k == 'D' ? "Choose where to" : k == 'L' && isBoom(*best) ? "Trucks or heap, and the load" : k == 'S' || k == 'L' ? "Set the target load" : k == 'H' ? "New shift" : k == 'N' ? "Open the plan" : k == 'P' ? "Name it" : "Set it"; }
    ml->Card(&c); if (!take || !may) return true;
    if (!panelSeen || now - panelSeen > 1500) {                // no windows in this game: the key steps through what there is
        auto f = Fields(pay, k == 'M' ? 4 : k == 'D' ? 3 : 2); std::string p; if (k == 'S' || k == 'L') { const int g = atoi(pay.c_str()); p = std::to_string(g >= (400) ? 0 : g < 100 ? g + 10 : g + 50); if (k == 'L' && isBoom(*best)) p = "0~" + std::to_string(boomMode(*best) % 3 + 1); } else if (k == 'H') p = usualOf('H'); else if (k == 'N') { static const char* const N_[] = { "0~1~1~1~0~1~1~1", "0~2~1~1~0~1~1~1", "0~2~2~2~0~1~1~1", "1~3~1~1~0~1~1~1", "2~1~2~0~0~1~1~1", "2~1~2~1~1~1~1~1" }; int at = -1; for (int j = 0; j < 6; j++) if (pay == N_[j]) at = j; p = N_[(at + 1) % 6]; } else if (k == 'P') { static const char* const N_[] = { "SITE", "NORTH", "EAST", "SOUTH", "WEST", "PARKING", "PIT", "YARD" }; int at = -1; for (int j = 0; j < 8; j++) if (f[1] == N_[j]) at = j; f[1] = N_[(at + 1) % 8]; p = Joined(f); } else if (k == 'B') { f[0] = std::to_string((atoi(f[0].c_str()) + 1) % 5); p = Joined(f); }
        else if (k == 'M') { const std::string t = f[1] + SEP + f[2] + SEP + f[3]; const int N = sizeof PRESET / sizeof *PRESET; int at = -1; for (int j = 0; j < N; j++) if (t == PRESET[j]) at = j; p = f[0] + SEP + PRESET[(at + 1) % N]; }
        else { int at = -1; for (int j = 0; j < (int)places.size(); j++) if (places[j].key == atoi(f[1].c_str())) at = j; f[1] = at + 1 < (int)places.size() ? std::to_string(places[at + 1].key) : "0"; p = Joined(f); }
        SetDev(*best, p); return true;
    }
    AcquireSRWLockExclusive(&panelLock); panel = PanelView(); panel.open = true; panel.kind = k; panel.name = *best; panel.payload = pay; if (k == 'L' && isBoom(*best)) panel.payload = std::to_string(atoi(pay.c_str())) + "~" + std::to_string(boomMode(*best)); memcpy(panelAt, me, sizeof panelAt); for (auto& p : places) panel.places.push_back({ p.key, p.label }); ReleaseSRWLockExclusive(&panelLock); ml->FreeMouse(MOD, 1); return true;
}
static void ClosePanel() { AcquireSRWLockExclusive(&panelLock); const bool was = panel.open; panel.open = false; ReleaseSRWLockExclusive(&panelLock); if (was) ml->FreeMouse(MOD, 0); }
static void LightFrame();
static void OrderFrame(uintptr_t site);
static void OnFrame(uintptr_t site_) { OrderFrame(site_); panelSeen = GetTickCount(); if (!panelSeen) panelSeen = 1; LightFrame(); AcquireSRWLockExclusive(&panelLock); if (panel.open) { MLImGui g; memset(&g, 0, sizeof g); if (ml->ImGui && ml->ImGui(&g)) PanelDraw(g, panel); } ReleaseSRWLockExclusive(&panelLock); }
// ---- the site guide, a page of the menu. What was done once stays ticked, also when it is taken down again
#include "guide.h"
static std::string guideMarks; static bool guideRead; static int guideAt;
static void GuideRecall() { if (guideRead) return; guideRead = true; guideMarks = LongGet(ml, MOD, "guide_done"); size_t n = 0; for (auto& c : Guide()) n += c.steps.size(); for (char& c : guideMarks) if (c != '1') c = '0'; guideMarks.resize(n, '0'); }
static bool MenuTick(bool key, const double* me, DWORD now);      // menu.h
// ---- what works, and where there is deck
static void DeckAt(int n) { deckAt.clear(); for (int i = 0; i < n; i++) if (!all[i].moving && !strncmp(all[i].id, "stl_slab", 8)) deckAt.push_back({ all[i].at[0], all[i].at[1], all[i].at[2], all[i].id[8] == '2' ? 2.56 : 5.28 }); }
static void Busy() {                                           // on the host, once a second: what really works, so that only that smokes
    busy_.clear(); const DWORD now = GetTickCount(); for (auto it = worked.begin(); it != worked.end();) if (now - it->second > 8000) it = worked.erase(it); else busy_[it->first] = true, ++it;
    for (auto& q : nodes) if (q.kind == K_GENSET && q.wired && (now_.genset > 0.01 || !q.paid)) busy_[q.name] = true;
    for (auto& b : bunkers) if (b.second.rock && b.second.ends && b.second.m3 > 0.3) busy_[b.first] = true;
    // a crusher and its screen raise dust only with rock on the way: from a feed with a pile in it, or a shaft that hoists
    std::vector<std::array<double, 3>> rock; for (auto& b : bunkers) if (b.second.rock && b.second.crusher && b.second.ends && b.second.m3 > 0.3) rock.push_back({ b.second.at[0], b.second.at[1], b.second.at[2] }); for (auto& s : stand) if (!strcmp(s.id, "stl_hfoot")) { auto r = shaftRate.find(s.name); if (r != shaftRate.end() && r->second > 0.01) rock.push_back({ s.at[0], s.at[1], s.at[2] }); }
    for (auto& q : nodes) if (q.user && q.on && (!strcmp(q.user->id, "stl_crusher") || !strcmp(q.user->id, "stl_screen"))) for (auto& r : rock) if (flat(r.data(), q.at) <= FEED_REACH) busy_[q.name] = true;
    for (auto& b : bins) { auto g = gives.find(b.first); if (g != gives.end() && now - g->second < 2000) busy_[b.first] = true; else busy_.erase(b.first); }      // only while something falls out of it
    for (auto& s : stacking) if (!bins.count(s.first)) busy_[s.first] = true; for (auto& s : silos) if (s.second.rate > 5) busy_[s.first] = true;
    for (auto& s : stand) { if (!strcmp(s.id, "stl_sort")) { auto c = carrying.find(s.name); if (c != carrying.end() && c->second.second > 0) busy_[s.name] = true; } if (!strcmp(s.id, "stl_chip")) { auto c = chippers.find(s.host); if (c != chippers.end() && (c->second.busy || c->second.stage)) busy_[s.name] = true; } }
}
