// Where to hook a section that is free for the crane. It hangs under the hook by its middle: an eye right above that hangs it level, any other one tips it over. If there is none,
// two eyes with the middle between them do, or the outermost four. They get a green light
struct LiftPlan { int n; double at[4][3]; };      // n: how many chains
static LiftPlan liftPlan(const std::vector<SBPlaced>& g) {
    LiftPlan P; P.n = 0; double c[3] = { 0, 0, 0 }, kg = 0, top = -1e9; struct E { double at[3]; }; std::vector<E> e;
    for (auto& p : g) {
        const TagDef* t = tagOf(p.id); if (!t) continue; double m[3]; SB_World(p.at, p.yaw, t->mid, m); for (int k = 0; k < 3; k++) c[k] += t->kg * m[k]; kg += t->kg;
        for (auto& o : EYESOF) { if (strcmp(o.id, p.id)) continue; for (int k = 0; k < o.n; k++) { const double a[3] = { EYEPTS[o.from + k][0], EYEPTS[o.from + k][1], EYEPTS[o.from + k][2] }; E q; SB_World(p.at, p.yaw, a, q.at); e.push_back(q); top = std::max(top, q.at[1]); } } }
    if (!(kg > 0) || e.empty()) return P; for (double& x : c) x /= kg; auto off = [&](double x, double z) { return hypot(x - c[0], z - c[2]); };
    e.erase(std::remove_if(e.begin(), e.end(), [&](const E& q) { return q.at[1] < top - 1 || q.at[1] < c[1]; }), e.end()); if (e.empty()) return P;      // those on top: a chain to one further down lies against what is above it
    const E* one = 0; for (auto& q : e) if (!one || off(q.at[0], q.at[2]) < off(one->at[0], one->at[2])) one = &q; if (off(one->at[0], one->at[2]) < .45) { P.n = 1; memcpy(P.at[0], one->at, 24); return P; }
    double best = 0; for (size_t a = 0; a < e.size(); a++) for (size_t b = a + 1; b < e.size(); b++) { const double w = hypot(e[a].at[0] - e[b].at[0], e[a].at[2] - e[b].at[2]), o = off((e[a].at[0] + e[b].at[0]) / 2, (e[a].at[2] + e[b].at[2]) / 2); if (o > .35 || w < 2 || w - 8 * o <= best) continue; best = w - 8 * o; P.n = 2; memcpy(P.at[0], e[a].at, 24); memcpy(P.at[1], e[b].at, 24); }
    if (P.n) return P; for (int k = 0; k < 4; k++) { const double s = k & 1 ? 1 : -1, r = k & 2 ? 1 : -1; const E* f = 0; double far_ = -1e9; for (auto& q : e) { const double v = s * (q.at[0] - c[0]) + r * (q.at[2] - c[2]); if (v > far_) far_ = v, f = &q; } bool had = false; for (int j = 0; j < P.n; j++) had |= dist(P.at[j], f->at) < .3; if (!had) memcpy(P.at[P.n++], f->at, 24); }
    return P;
}
static int liftChains;      // for the card: how many eyes are lit on the nearest section
static void LiftMarks(int n, const double* me, bool foot, DWORD now) {
    static DWORD at; if (at && now - at < 120) return; at = now ? now : 1; std::vector<GlowBox> v; double near2 = 1e9; liftChains = 0;
    if (foot) for (auto& h : hoists) {
        if (!h.manual || h.stage != 1) continue; std::vector<SBPlaced> g; for (auto& q : h.p) { const int i = byName(n, q.name); if (i >= 0) g.push_back(all[i]); } if (g.size() != h.p.size()) continue; const double d = hypot(g[0].at[0] - me[0], g[0].at[2] - me[2]); if (d > 45) continue;
        if (acos(std::max(-1.0, std::min(1.0, rg::turn(h.w.R, { 0, 1, 0 })[1]))) > .1) continue;      // it hangs or leans: their places are not known like this, and it is hooked already
        const LiftPlan P = liftPlan(g); if (d < near2) near2 = d, liftChains = P.n; for (int k = 0; k < P.n; k++) { GlowBox b; memcpy(b.at, P.at[k], 24); static const double I[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 }; memcpy(b.axes, I, sizeof I); b.half[0] = b.half[2] = .16; b.half[1] = .2; b.rgba = (double)0x50FF70FFu; v.push_back(b); } }
    AcquireSRWLockExclusive(&lookLock); markN = 0; for (auto& b : v) if (markN < 12) marks_[markN++] = b; markAt = now; ReleaseSRWLockExclusive(&lookLock);
}
