// The staging pad. It finds the site plan near it, brings the next parts of it as many as it has room for, and lays them out: long ones in rows on the bearers, floors and walls in stacks, what
// is built first within reach. Green light shows the part to take next and where it goes; it follows what was picked up. Foundations are not brought here: they are made where they stay.
// Laying down and paying is the auto builder's (layout.h), turning a part on its side is the kit's (lay.h). The host's game brings; the light is worked out in every player's
static const double STAGE_HX = 8.8, STAGE_HZ = 5.0, STAGE_BEAR = .36, STAGE_FAR = 150, STAGE_BY = 8; static const int STAGE_MOST = 40;
struct StageLot { const PlanPart* part; double q[4], half[3], mid[3]; int high; };      // q: how it lies on the pad, half and mid: the box it takes there, high: how many on top of each other
struct StageSpot { const PlanPart* part; double at[3], q[4]; };      // in the pad
struct StageRect { double x0, x1, z0, z1; };
static void stageTurn(const double* q, const double* v, double* o) { const double x = q[0], y = q[1], z = q[2], w = q[3], tx = 2 * (y * v[2] - z * v[1]), ty = 2 * (z * v[0] - x * v[2]), tz = 2 * (x * v[1] - y * v[0]); o[0] = v[0] + w * tx + y * tz - z * ty; o[1] = v[1] + w * ty + z * tx - x * tz; o[2] = v[2] + w * tz + x * ty - y * tx; }
static void stageMul(const double* a, const double* b, double* o) { const double r[4] = { a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0], a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2] }; memcpy(o, r, 32); }
static StageLot stageLot(const PlanPart* p) {
    StageLot L; L.part = p; const double d[3] = { p->hi[0] - p->lo[0], p->hi[1] - p->lo[1], p->hi[2] - p->lo[2] }, s = sqrt(.5); double q[4] = { 0, 0, 0, 1 }; const double thin = std::min(d[0], d[2]), wide = std::max(d[0], d[2]);
    if (d[1] > 2.5 && wide < 1.3) { const double z[4] = { 0, 0, -s, s }; memcpy(q, z, 32); }      // a post: its head points along the pad
    else if (d[1] > 1.2 && thin < .85 && wide > 2.5) { if (d[2] < d[0]) { const double x[4] = { s, 0, 0, s }; memcpy(q, x, 32); } else { const double z[4] = { 0, 0, s, s }; memcpy(q, z, 32); } }      // a wall, a truss, a rail: on its side
    const bool slope = !strcmp(p->id, "stl_roof"); if (slope) { const double a = atan(.163) / 2, z[4] = { 0, 0, sin(a), cos(a) }; memcpy(q, z, 32); }      // the hall's roof panel lies flat on its slope
    auto box = [&](bool solid = false) { const double* pl = solid ? p->slo : p->lo; const double* ph = solid ? p->shi : p->hi; double lo[3] = { 1e9, 1e9, 1e9 }, hi[3] = { -1e9, -1e9, -1e9 }; for (int k = 0; k < 8; k++) { const double v[3] = { k & 1 ? ph[0] : pl[0], k & 2 ? ph[1] : pl[1], k & 4 ? ph[2] : pl[2] }; double o[3]; stageTurn(q, v, o); for (int j = 0; j < 3; j++) lo[j] = std::min(lo[j], o[j]), hi[j] = std::max(hi[j], o[j]); } for (int j = 0; j < 3; j++) if (!solid || j == 1) L.half[j] = (hi[j] - lo[j]) / 2, L.mid[j] = (hi[j] + lo[j]) / 2; };
    box(); if (L.half[2] > L.half[0] + .05) { const double y[4] = { 0, s, 0, s }; stageMul(y, q, q); box(); } memcpy(L.q, q, 32);
    box(true);      // it lies on what it bumps into, which is less high than what is drawn: a stack laid by the drawing would drop
    if (slope) L.half[1] = .10, L.mid[1] = .76;      // measured on the bench
    const bool flat_ = L.half[2] > 1.2 && L.half[1] < .5; L.high = flat_ ? std::max(1, std::min(std::min(4, (int)(1.7 / (2 * L.half[1]))), (int)(26000 / std::max(1.0, p->kg)))) : 1; return L;
}
static bool stageFits(const StageLot& L) { return L.half[0] < 12.6 && L.half[2] < STAGE_HZ - .2 && (L.half[0] < STAGE_HX || L.half[2] < .7); }      // a long girder may stand out at both ends
static bool stageRoom(const std::vector<StageRect>& R, double hx, double hz, double* x, double* z) {      // the first free place, from the left, from the front
    const double X = std::max(0.0, STAGE_HX - .1 - hx), Z = STAGE_HZ - .3 - hz; if (Z < 0) return false;
    for (double cx = -X; cx <= X + 1e-6; cx += .2) for (double cz = Z; cz >= -Z - 1e-6; cz -= .1) { bool ok = true; for (auto& r : R) if (cx + hx > r.x0 - .12 && cx - hx < r.x1 + .12 && cz + hz > r.z0 - .22 && cz - hz < r.z1 + .22) { ok = false; break; } if (ok) { *x = cx; *z = cz; return true; } }
    return false;
}
// what to bring: the parts still missing, in the order they are built, less what lies about already. Once one of a step finds no room, nothing of a later step is brought
static std::vector<StageSpot> StagePack(const SitePlan& q, std::map<std::string, int> have, std::vector<StageRect> taken, double* usd, int* tooLarge) {
    std::vector<StageSpot> S; *usd = 0; *tooLarge = 0; std::vector<std::pair<const PlanPart*, int>> groups; int n = 0, last = -1;
    std::vector<int> order; for (size_t k = 0; k < q.plan.pieces.size(); k++) order.push_back((int)k); std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return q.plan.pieces[a].step < q.plan.pieces[b].step; });
    struct G { const PlanPart* part; int n, step; }; std::vector<G> g; for (int k : order) { const PlanPiece& p = q.plan.pieces[k]; if (q.done[k] || !p.part->bolts) continue; auto h = have.find(p.part->id); if (h != have.end() && h->second > 0) { h->second--; continue; } if (!stageFits(stageLot(p.part))) { ++*tooLarge; continue; } bool put = false; for (auto& e : g) if (e.part == p.part && e.step == p.step) e.n++, put = true; if (!put) g.push_back({ p.part, 1, p.step }); }
    bool full = false; for (auto& e : g) { if (n >= STAGE_MOST || (full && e.step != last)) break; last = e.step; const StageLot L = stageLot(e.part);
        while (e.n > 0 && n < STAGE_MOST) { double x, z; if (!stageRoom(taken, L.half[0], L.half[2], &x, &z)) { full = true; break; } taken.push_back({ x - L.half[0], x + L.half[0], z - L.half[2], z + L.half[2] });
            for (int k = 0; k < L.high && e.n > 0 && n < STAGE_MOST; k++, e.n--, n++) { StageSpot s; s.part = e.part; memcpy(s.q, L.q, 32); s.at[0] = x - L.mid[0]; s.at[2] = z - L.mid[2]; s.at[1] = STAGE_BEAR + .02 + (2 * L.half[1] + .025) * k + L.half[1] - L.mid[1]; S.push_back(s); *usd += e.part->usd; } } }
    return S;
}
struct StagePad { std::string name, plan, say, hint; double at[3], usd; float yaw; int lies, comes, large, step; }; static std::map<std::string, StagePad> stages_; static std::vector<LightBox> stageBoxes_; static int (*stagePose)(const char*, double*, double*);
static bool stageOn(const StagePad& s, const double* w) { double l[3]; Local(s.at, s.yaw, w, l); return fabs(l[0]) < STAGE_HX + 1 && fabs(l[2]) < STAGE_HZ + 1 && l[1] > -.5 && l[1] < 8; }
static int stageBolts(const char* name) { static int (*f)(const char*, int*, int*); if (!f) f = (int (*)(const char*, int*, int*))kit_("STL_EndsV1"); int up = 0, of = 0; return f && f(name, &up, &of) >= 0 ? up : 0; }
// the loose steel that counts for this job: what a pad brought, what lies on one, and what lies beside the building. Not what stands about elsewhere, in the showcase or half bolted to another building
static std::vector<int> stageLoose(int n, const StagePad& s, const SitePlan& q) {
    std::vector<int> v; for (int i = 0; i < n; i++) { if (all[i].moving || strncmp(all[i].id, "stl_", 4) || hypot(all[i].at[0] - s.at[0], all[i].at[2] - s.at[2]) > STAGE_FAR + 60) continue; const PlanPart* p = planPart(all[i].id); if (!p || !p->bolts || bolted(all[i].name) != 0) continue; double l[3]; Local(q.at, q.yaw, all[i].at, l); const Plan& P = q.plan;
        const bool in = l[0] > P.x0 - 1 && l[0] < P.x1 + 1 && l[2] > P.z0 - 1 && l[2] < P.z1 + 1, by = l[0] > P.x0 - STAGE_BY && l[0] < P.x1 + STAGE_BY && l[2] > P.z0 - STAGE_BY && l[2] < P.z1 + STAGE_BY; if (!in && stageBolts(all[i].name)) continue; if (by || stageOn(s, all[i].at) || padBrought.count(all[i].name)) v.push_back(i); }
    return v; }
static bool stageBox(int i, const PlanPart* p, LightBox* b, unsigned rgba) {      // the part as it lies
    double o[3], R[9]; if (!stagePose) stagePose = (int (*)(const char*, double*, double*))kit_("STL_PoseV1"); if (!stagePose || !stagePose(all[i].name, o, R)) return false; double c[3]; for (int j = 0; j < 3; j++) c[j] = (p->lo[j] + p->hi[j]) / 2, b->half[j] = (p->hi[j] - p->lo[j]) / 2 + .02; for (int j = 0; j < 3; j++) b->at[j] = o[j] + c[0] * R[j] + c[1] * R[3 + j] + c[2] * R[6 + j]; memcpy(b->axes, R, sizeof R); b->rgba = rgba; return true;
}
static void Stages(int n, const double* me) {      // once a second, right after the plans
    std::map<std::string, StagePad> now_; std::vector<LightBox> light; AcquireSRWLockShared(&planLock);
    for (int i = 0; i < n; i++) {
        if (all[i].moving || strcmp(all[i].id, "stl_stage")) continue; StagePad s; s.name = all[i].name; memcpy(s.at, all[i].at, 24); s.yaw = all[i].yaw; s.lies = s.comes = s.large = 0; s.usd = 0; s.step = -1; const SitePlan* q = NULL; double best = STAGE_FAR;
        for (auto& e : sitePlans) { double m[3] = { (e.second.plan.x0 + e.second.plan.x1) / 2, 0, (e.second.plan.z0 + e.second.plan.z1) / 2 }, w[3]; planWorld(e.second, m, w); const double d = hypot(w[0] - s.at[0], w[2] - s.at[2]) + (e.second.left ? 0 : 60); if (d < best) best = d, q = &e.second, s.plan = e.first; }
        if (!q) { s.say = "No site plan within 150 m"; s.hint = "Set a site plan board down and choose what to build"; now_[s.name] = s; continue; } if (!q->left) { s.say = q->say; s.hint = ""; now_[s.name] = s; continue; }
        const std::vector<int> v = stageLoose(n, s, *q); std::vector<int> off; std::map<std::string, int> have; for (int k : v) { have[all[k].id]++; if (stageOn(s, all[k].at)) s.lies++; else off.push_back(k); }
        s.step = q->step; std::map<std::string, int> miss; for (size_t k = 0; k < q->plan.pieces.size(); k++) if (!q->done[k] && q->plan.pieces[k].step == q->step) miss[q->plan.pieces[k].part->id]++;
        bool ground = false; for (auto& m : miss) if (!planPart(m.first.c_str())->bolts) ground = true;
        std::vector<StageRect> none; const auto S = StagePack(*q, have, none, &s.usd, &s.large); s.comes = (int)S.size(); s.say = q->say; char b[160]; if (ground) snprintf(b, sizeof b, "%s", "Foundations are laid at their place first, not here"); else { const int near_ = (int)off.size(); char c[48] = ""; if (near_) snprintf(c, sizeof c, ", %d more by the building", near_); snprintf(b, sizeof b, s.lies ? "%d here%s. The next one is lit green" : "%d here%s. Bring the next parts", s.lies, c); } s.hint = b;
        // the light: one that was picked up shows where it goes. Is none off the pad, the next one on it is lit, and its place
        if (me && hypot(s.at[0] - me[0], s.at[2] - me[2]) < STAGE_FAR && !ground) {
            auto home = [&](const char* id, const double* from) { int g = -1; double e = 1e9; for (size_t k = 0; k < q->plan.pieces.size(); k++) { const PlanPiece& p = q->plan.pieces[k]; if (q->done[k] || p.step != q->step || !planSame(id, p.part->id)) continue; double w[3]; planWorld(*q, p.p, w); const double d = from ? hypot(w[0] - from[0], w[2] - from[2]) : 0; if (d < e) e = d, g = (int)k; } return g; };
            int take = -1, to = -1; double d = 60; for (int k : off) { const int h = home(all[k].id, all[k].at); if (h < 0) continue; const double e = hypot(all[k].at[0] - me[0], all[k].at[2] - me[2]); if (e < d) d = e, take = k, to = h; }
            if (take < 0) { for (size_t k = 0; k < q->plan.pieces.size() && take < 0; k++) { const PlanPiece& p = q->plan.pieces[k]; if (q->done[k] || p.step != q->step) continue; double top = -1e9; for (int j : v) if (planSame(all[j].id, p.part->id) && stageOn(s, all[j].at)) { double w[3]; planWorld(*q, p.p, w); const double y = all[j].at[1] * 20 - .01 * hypot(all[j].at[0] - w[0], all[j].at[2] - w[2]); if (y > top) top = y, take = j, to = (int)k; } } if (take >= 0) to = home(all[take].id, NULL); LightBox l; if (take >= 0 && stageBox(take, planPart(all[take].id), &l, 0x46E68CFF)) light.push_back(l); }
            if (to >= 0) { const PlanPiece& p = q->plan.pieces[to]; double w[3]; planWorld(*q, p.p, w); for (auto& pb : planBoxes(*p.part)) { LightBox l; double c[3]; for (int j = 0; j < 3; j++) c[j] = (pb.lo[j] + pb.hi[j]) / 2, l.half[j] = std::max(.03, (pb.hi[j] - pb.lo[j]) / 2 + .03); SB_World(w, q->yaw + p.yaw, c, l.at); const double C = cos(q->yaw + p.yaw), Z = sin(q->yaw + p.yaw), A[9] = { C, 0, -Z, 0, 1, 0, Z, 0, C }; memcpy(l.axes, A, sizeof A); l.rgba = 0x46E68CFF; light.push_back(l); } }
        }
        now_[s.name] = s;
    }
    ReleaseSRWLockShared(&planLock); AcquireSRWLockExclusive(&planLock); stages_.swap(now_); stageBoxes_.swap(light); ReleaseSRWLockExclusive(&planLock);
}
static std::vector<LightBox> StageLight() { AcquireSRWLockShared(&planLock); const std::vector<LightBox> v = stageBoxes_; ReleaseSRWLockShared(&planLock); return v; }
static std::string StageBring(const std::string& name, uintptr_t site, DWORD now) {      // on the host
    if (lay_.on) return "One thing after the other: something is being built or brought already"; auto it = stages_.find(name); if (it == stages_.end()) return "Try again in a moment"; const StagePad s = it->second; auto q = sitePlans.find(s.plan); if (q == sitePlans.end() || !q->second.left) return s.say;
    static SBPlaced got[2048]; int n = SB_AllPlaced(site, got, 2048); n = std::min(n, 2048); memcpy(all, got, sizeof(SBPlaced) * std::max(0, n)); std::map<std::string, int> have; std::vector<StageRect> R; for (int k : stageLoose(n, s, q->second)) { have[all[k].id]++; }
    for (int i = 0; i < n; i++) { if (all[i].name == s.name || strncmp(all[i].id, "stl_", 4) || !stageOn(s, all[i].at)) continue; const PlanPart* p = planPart(all[i].id); double o[3], M_[9]; const double C = cos(all[i].yaw), Z = sin(all[i].yaw), A[9] = { C, 0, -Z, 0, 1, 0, Z, 0, C }; memcpy(o, all[i].at, 24); memcpy(M_, A, sizeof A); if (!stagePose) stagePose = (int (*)(const char*, double*, double*))kit_("STL_PoseV1"); if (stagePose) stagePose(all[i].name, o, M_); static const double SM[2][3] = { { -.8, 0, -.8 }, { .8, 1, .8 } }; const double* lo = p ? p->lo : SM[0]; const double* hi = p ? p->hi : SM[1];
        StageRect r = { 1e9, -1e9, 1e9, -1e9 }; for (int k = 0; k < 8; k++) { const double v[3] = { k & 1 ? hi[0] : lo[0], k & 2 ? hi[1] : lo[1], k & 4 ? hi[2] : lo[2] }; double w[3], l[3]; for (int j = 0; j < 3; j++) w[j] = o[j] + v[0] * M_[j] + v[1] * M_[3 + j] + v[2] * M_[6 + j]; Local(s.at, s.yaw, w, l); r.x0 = std::min(r.x0, l[0]); r.x1 = std::max(r.x1, l[0]); r.z0 = std::min(r.z0, l[2]); r.z1 = std::max(r.z1, l[2]); } R.push_back(r); }
    double usd; int large; const auto S = StagePack(q->second, have, R, &usd, &large); if (S.empty()) { if (large) return "What is left is too large for the pad: take it from the build menu"; bool left = false; for (size_t k = 0; k < q->second.done.size(); k++) if (!q->second.done[k] && q->second.plan.pieces[k].part->bolts) left = true; return !left ? "Only foundations are left. They are laid at their place" : R.empty() ? "Everything that is missing lies on the site already" : "No room, or all of it is here. Take parts off the pad first"; }
    SiteLay L; L.name = "Staging pad"; for (auto& p : S) { LayPiece e; e.id = p.part->id; SB_World(s.at, s.yaw, p.at, e.at); e.yaw = s.yaw; const double y[4] = { 0, sin(s.yaw / 2.0), 0, cos(s.yaw / 2.0) }; stageMul(y, p.q, e.q); e.lie = true; L.p.push_back(e); }
    char b[160]; double* bank_ = Account(site); if (bank_ && *bank_ < usd) { snprintf(b, sizeof b, "%zu parts cost $%.0f and you have $%.0f", S.size(), usd, std::max(0.0, *bank_)); return b; }
    LayoutStart(L, NULL, site, now); lay_.paid = true; snprintf(b, sizeof b, "%zu parts for $%.0f are on their way to the pad. Keep off it", S.size(), usd); ml->Log(MOD, "staging: %s, plan %s: %zu parts, $%.0f, %zu places taken, %d too large", name.c_str(), s.plan.c_str(), S.size(), usd, R.size(), large); return b;
}
static bool StageCard(const double* me, bool may, bool take, MLCard* c, char* state, size_t ns, char* hint, size_t nh, char* key, size_t nk) {
    AcquireSRWLockShared(&planLock); StagePad s; bool got = false; for (auto& e : stages_) { double l[3]; Local(e.second.at, e.second.yaw, me, l); if (fabs(l[0]) < STAGE_HX + 2 && fabs(l[2]) < STAGE_HZ + 2.5 && l[1] > -2 && l[1] < 6) { s = e.second; got = true; break; } } ReleaseSRWLockShared(&planLock); if (!got) return false;
    c->title = "Staging pad"; const std::string w = LayoutState(); snprintf(state, ns, "%s", w.empty() ? s.say.c_str() : w.c_str()); snprintf(hint, nh, "%s", s.hint.c_str());
    if (may && !s.plan.empty()) { ml->KeyName(MOD, "take", key, nk); c->keys = 1; c->key[0] = key; c->what[0] = "Bring the next parts"; if (take) { if (isHost) ml->Toast(StageBring(s.name, laySite, GetTickCount()).c_str()); else if (!link_.Ask("Y " + s.name)) ml->Toast("The host's game does not answer"); } } return true;
}
static uintptr_t laySite_() { return laySite; }
