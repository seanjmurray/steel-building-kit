// Quick placing (setting "placing", the host's): in CZ Site Build's view a piece in hand goes straight to a free place of its own, at its height, without a crane.
//   crane   as ever: it is set down on the ground and craned
//   hang    it is held in its place, its bolts are the player's: nothing stands on it until they are in
//   bolted  it comes bolted
// CZ asks the magnet in each tick of its view where the piece in hand would rather be, and puts it down there. What it was told last is kept by the piece's
// machine, and once the piece is out of the hands and still there, it is nailed.
enum { Q_CRANE, Q_HANG, Q_BOLTED }; static int quickHow;
struct QuickPlace { std::string host; int slot; double at[3]; float yaw; bool turns; };
struct QuickSay { QuickPlace to; DWORD at; }; static std::map<uintptr_t, QuickSay> quickSaid;
static int MarkBox(uintptr_t id, const double* at, const double* axes, const double* half, unsigned rgba) {      // SB_Mark of CZ Site Build 1.1.23 on
    static int (*f)(uintptr_t, const double*, const double*, const double*, unsigned) = NULL; static int tries = 0; if (!f && tries < 100) { tries++; HMODULE m = GetModuleHandleW(L"site_build.dll"); if (!m) m = GetModuleHandleW(L"site_build.1.dll"); if (m) f = (int (*)(uintptr_t, const double*, const double*, const double*, unsigned))(void*)GetProcAddress(m, "SB_MarkV1"); }
    return f ? f(id, at, axes, half, rgba) : -1;
}
static double sizeOf(const char* id, double* lo, double* hi) {      // its box; how far the mouse may be from its middle
    const Shape* S = shapeOf(id); for (int c = 0; c < 3; c++) lo[c] = 1e9, hi[c] = -1e9; for (int k = 0; S && k < S->n; k++) for (int c = 0; c < 3; c++) lo[c] = std::min(lo[c], (double)HUGS[S->first + k].lo[c]), hi[c] = std::max(hi[c], (double)HUGS[S->first + k].hi[c]);
    if (!S || !S->n) for (int c = 0; c < 3; c++) lo[c] = c == 1 ? 0 : -0.5, hi[c] = c == 1 ? 1 : 0.5; return std::max(2.5, std::min(5.0, 0.5 * std::min(hi[0] - lo[0], hi[2] - lo[2]) + 1.5));
}
static double fromRay(const double* eye, const double* dir, const double* p) { double v[3], t = 0; for (int c = 0; c < 3; c++) v[c] = p[c] - eye[c], t += v[c] * dir[c]; if (t < 0) return 1e9; double d = 0; for (int c = 0; c < 3; c++) d += (v[c] - t * dir[c]) * (v[c] - t * dir[c]); return sqrt(d) + 0.002 * t; }      // of two behind each other, the nearer
static int QuickMagnet(uintptr_t site, uintptr_t machine, const char* id, double at[3], float* yaw, uintptr_t* with) {
    if (quickHow == Q_CRANE || guest_ || !steel(id) || !isPanel(id)) return 0; const DWORD now = GetTickCount(); static std::vector<QuickPlace> P; static std::string of; static DWORD when; static uintptr_t where; static double by[3]; static size_t had; static int blocked;
    double eye[3], dir[3]; const bool ray = SB_Ray(eye, dir) == 1; double lo[3], hi[3]; const double most = sizeOf(id, lo, hi);
    auto far_ = [&](const double* t) { const double foot[3] = { t[0], t[1] + (lo[1] + hi[1]) / 2, t[2] }, top[3] = { t[0], t[1] + hi[1], t[2] }; if (!ray) return hypot(t[0] - at[0], t[2] - at[2]) + 0.05 * fabs(t[1] - at[1]); return std::min(fromRay(eye, dir, t), std::min(fromRay(eye, dir, foot), fromRay(eye, dir, top))); };
    // which places are free is asked four times a second: it goes through everything that is bolted
    if (of != id || where != site || now - when > 250 || had != nails.size() || hypot(by[0] - at[0], by[2] - at[2]) > 6) {
        of = id; where = site; when = now; had = nails.size(); memcpy(by, at, sizeof by); P.clear(); blocked = 0; int n = SB_AllPlaced(site, all, 2048); n = std::min(2048, std::max(0, n)); SBPlaced me; memset(&me, 0, sizeof me); me.id = id; me.machine = machine; me.yaw = *yaw; memcpy(me.at, at, sizeof me.at);
        struct C { double e; int h, s; double t[3]; }; std::vector<C> L; for (int s : slotsOf(id)) for (int h = 0; h < n; h++) { if (all[h].moving || all[h].machine == machine || strcmp(all[h].id, SLOTS[s].host) || hypot(all[h].at[0] - at[0], all[h].at[2] - at[2]) > 60) continue; C c; c.h = h; c.s = s; aim(n, me, all[h], SLOTS[s], c.t, true); c.e = far_(c.t); if (c.e < 30) L.push_back(c); }
        std::sort(L.begin(), L.end(), [](const C& a, const C& b) { return a.e < b.e; }); int asked = 0;
        for (auto& c : L) { if (P.size() >= 24 || ++asked > 90) break; if (taken(all[c.h].name, c.s)) continue; if (!allowed(n, all[c.h], SLOTS[c.s], c.t)) { bool there = false; if (c.e < most) for (int i = 0; i < n && !there; i++) there = !all[i].moving && all[i].machine != machine && !strcmp(all[i].id, id) && dist(all[i].at, c.t) < 0.6; if (c.e < most && !there) blocked++; continue; }
            QuickPlace q; q.host = all[c.h].name; q.slot = c.s; memcpy(q.at, c.t, sizeof q.at); q.yaw = (float)remainder(yawOf(all[c.h], SLOTS[c.s]), 6.283185307179586); q.turns = SLOTS[c.s].face != 7; P.push_back(q); }
    }
    const QuickPlace* to = 0; double best = most; for (auto& q : P) { const double e = far_(q.at) + (q.turns ? (oneWay(id) ? 0.6 : 0.05) * turn(q.yaw, *yaw) : 0); if (e < best) best = e, to = &q; }
    int k = 0; for (auto& q : P) { if (&q == to || ++k > 12) continue; const double c[3] = { (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2 }, h[3] = { (hi[0] - lo[0]) / 2, (hi[1] - lo[1]) / 2, (hi[2] - lo[2]) / 2 }, C = cos(q.yaw), S = sin(q.yaw), A[9] = { C, 0, -S, 0, 1, 0, S, 0, C }; double w[3]; SB_World(q.at, q.yaw, c, w); MarkBox(0x51000000u + k, w, A, h, 0x46DC6450u); }      // where else it could go
    if (!to) { quickSaid.erase(machine); static DWORD told; if (blocked && now - told > 12000) { told = now; ml->Toast("There is a place for it, but what carries it is not all bolted yet"); } else if (!blocked && P.empty() && strstr(id, "_col") && now - told > 12000) { told = now; ml->Toast("No free place for a column near here: it starts on a ready-made bay or on anchor plates, not on a floor piece"); } return 0; }
    memcpy(at, to->at, sizeof to->at); if (to->turns) *yaw = to->yaw; QuickSay& q = quickSaid[machine]; q.to = *to; q.to.yaw = *yaw; q.at = now; if (with) for (int n = SB_AllPlaced(site, all, 2048), i = 0; i < std::min(n, 2048); i++) if (to->host == all[i].name) { *with = all[i].machine; break; } return 2;
}
static void QuickTick(uintptr_t site, int n, DWORD now) {      // before anything looks at what was newly set down
    static uintptr_t of; if (of != site) of = site, quickSaid.clear();
    for (auto it = quickSaid.begin(); it != quickSaid.end();) {
        const QuickSay q = it->second; int i = -1; for (int k = 0; k < n && i < 0; k++) if (all[k].machine == it->first) i = k; const int h = byName(n, q.to.host);
        if (i < 0 || h < 0 || all[i].moving) { if (now - q.at > 3000) it = quickSaid.erase(it); else ++it; continue; } it = quickSaid.erase(it); SBPlaced& p = all[i];
        if (strcmp(p.id, SLOTS[q.to.slot].panel) || dist(p.at, q.to.at) > 0.35 || (q.to.turns && turn(p.yaw, q.to.yaw) > 0.15) || nails.count(p.name) || taken(q.to.host.c_str(), q.to.slot)) continue;
        const int full = fullOf(p.id); Nail k = { q.to.host, q.to.slot, 0, now, now, false, quickHow == Q_BOLTED ? full : 0, full }; k.pinned = quickHow != Q_BOLTED; seen[p.name] = true; nails[p.name] = k; keepBolts(p, k); SB_Put(site, p.machine, q.to.at, q.to.yaw); memcpy(p.at, q.to.at, sizeof p.at); p.yaw = q.to.yaw;
        ml->Log(MOD, "quick: %s in its place on %s, %s", p.name, q.to.host.c_str(), quickHow == Q_BOLTED ? "bolted" : "to be bolted"); static bool said; if (!said && quickHow == Q_HANG) said = true, ml->Toast("It is held in its place. Bolt it before anything goes on it");
    }
}
