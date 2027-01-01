// Site plans on the site. A plan board stands beside the job; what it is set to is painted on the ground and marked with cones, the pieces still to
// come show as boxes of light (CZ Site Build draws them, from 1.1.23), and what is built is ticked off. Once a foundation of it lies there, the
// plan goes to that foundation: it need not be laid to the centimetre.
#include "plan_layout.h"
struct SitePlan { std::string set; Plan plan; std::vector<char> done; int left, step, of, got; double at[3]; float yaw; bool anchored, was; std::vector<std::array<double, 2>> pts; std::vector<double> h; std::vector<std::array<int, 2>> strips; std::vector<int> cones; std::string say; };
static bool planTurned(const char* id, double built, double planned);      // api.h
static std::map<std::string, SitePlan> sitePlans; static SRWLOCK planLock = SRWLOCK_INIT;
#include "light.h"
static std::vector<LightBox> lightBoxes; static int lightsDrawn = -2;
static int LightUp(uintptr_t id, const LightBox& b) {
    static int (*f)(uintptr_t, const double*, const double*, const double*, unsigned) = NULL; static int tries = 0;
    if (!f && tries < 100) { tries++; HMODULE m = GetModuleHandleW(L"site_build.dll"); if (!m) m = GetModuleHandleW(L"site_build.1.dll"); if (m) f = (int (*)(uintptr_t, const double*, const double*, const double*, unsigned))(void*)GetProcAddress(m, "SB_MarkV1"); }
    return f ? f(id, b.at, b.axes, b.half, b.rgba) : -1;
}
static void planWorld(const SitePlan& q, const double* p, double* w) { SB_World(q.at, q.yaw, p, w); }
static double GateCount() { return (double)gates.size(); }
static double PlanCount() { double k = 0; AcquireSRWLockShared(&planLock); for (auto& q : sitePlans) k += q.second.anchored; ReleaseSRWLockShared(&planLock); return k; }
static const int PLAN_STRIPS = 72, PLAN_CONES = 18; static const size_t LIGHTS_MOST = 110;
static void Plans(int n, const double* me) {                    // once a second, in every player's game
    AcquireSRWLockExclusive(&planLock); std::map<std::string, SitePlan> now_; std::vector<std::pair<double, LightBox>> boxes;
    for (int i = 0; i < n; i++) {
        if (all[i].moving || strcmp(all[i].id, "stl_plan")) continue; const std::string name = all[i].name; auto d = dev.find(name); const std::string set = d == dev.end() ? usualOf('N') : d->second;
        SitePlan q; auto o = sitePlans.find(name); if (o != sitePlans.end()) q = o->second; else q.left = -1, q.was = true, q.anchored = false;
        const PlanSet s = PlanOf(Fields(set, 10)); if (q.set != set || q.plan.pieces.empty()) { q.set = set; q.plan = Layout(s); q.was = true; q.left = -1; }
        const Plan& P = q.plan; const double up0 = s.type == 3 ? 0 : s.type == 2 ? -(s.base ? 1.305 : 1.085) : s.type == 0 ? (s.base ? 0.55 : 0.2) : s.base ? 0 : 0.2; double at[3] = { all[i].at[0], all[i].at[1] + up0, all[i].at[2] }; float yaw = all[i].yaw;
        // a foundation that lies near its place takes the whole plan with it
        double bestD = 2.6; int bp = -1, bi = -1; double by = 0;
        for (int j = 0; j < n; j++) { if (all[j].moving || strncmp(all[j].id, "stl_", 4)) continue; for (size_t k = 0; k < P.pieces.size() && P.pieces[k].step == 0; k++) { if (strcmp(all[j].id, P.pieces[k].part->id)) continue; double w[3]; SB_World(at, yaw, P.pieces[k].p, w); const double e = hypot(w[0] - all[j].at[0], w[2] - all[j].at[2]); if (e > bestD - 1e-3 || fabs(w[1] - all[j].at[1]) > 8) continue;
            const double sym = s.type == 3 ? 2 * PLAN_PI : planTurn(all[j].id); double t = fmod((double)all[j].yaw - yaw - P.pieces[k].yaw, sym); if (t > sym / 2) t -= sym; if (t < -sym / 2) t += sym; if (fabs(t) > 0.4) continue; bestD = e; bp = (int)k; bi = j; by = t; } }
        q.anchored = bi >= 0; if (bi >= 0) { yaw += (float)by; double o0[3] = { 0, 0, 0 }, w[3]; SB_World(o0, yaw, P.pieces[bp].p, w); for (int j = 0; j < 3; j++) at[j] = all[bi].at[j] - w[j]; }
        memcpy(q.at, at, sizeof at); q.yaw = yaw;
        // what stands
        const double cx = (P.x0 + P.x1) / 2, cz = (P.z0 + P.z1) / 2, far_ = hypot(P.x1 - P.x0, P.z1 - P.z0) / 2 + 9; const double cp[3] = { cx, 0, cz }; double cw[3]; planWorld(q, cp, cw); std::vector<int> near_; for (int j = 0; j < n; j++) if (!all[j].moving && !strncmp(all[j].id, "stl_", 4) && hypot(all[j].at[0] - cw[0], all[j].at[2] - cw[2]) < far_) near_.push_back(j);
        q.done.assign(P.pieces.size(), 0); std::vector<int> of(P.steps.size(), 0), got(P.steps.size(), 0); int left = 0;
        for (size_t k = 0; k < P.pieces.size(); k++) { const PlanPiece& p = P.pieces[k]; double w[3]; planWorld(q, p.p, w); for (int j : near_) if (planSame(all[j].id, p.part->id) && hypot(all[j].at[0] - w[0], all[j].at[2] - w[2]) < 0.6 && fabs(all[j].at[1] - w[1]) < 0.8 && planTurned(all[j].id, all[j].yaw, q.yaw + p.yaw)) { if (p.step == 0 || bolted(all[j].name) != 0 || !p.part->bolts) { q.done[k] = 1; break; } } if (!q.done[k] && !strcmp(p.part->id, "stl_derrick")) for (int j : near_) if (!strcmp(all[j].id, "stl_pjack") && hypot(all[j].at[0] - w[0], all[j].at[2] - w[2]) < 5) q.done[k] = 1;      // it has drilled, and made room for the pump
            of[p.step]++; if (q.done[k]) got[p.step]++; else left++; }
        q.step = -1; for (size_t k = 0; k < of.size(); k++) if (got[k] < of[k]) { q.step = (int)k; break; } char b[160]; if (q.step < 0) snprintf(b, sizeof b, "%s: finished", P.title.c_str()); else q.of = of[q.step], q.got = got[q.step], snprintf(b, sizeof b, "Next: %s, %d of %d", P.steps[q.step].c_str(), q.got, q.of); q.say = b;
        if (left == 0 && q.left > 0 && !q.was) { snprintf(b, sizeof b, "%s: finished", P.title.c_str()); ml->Toast(b); if (isHost) ApiEvent("plan_finished", name, P.title, (double)P.pieces.size()); ml->Log(MOD, "%s: %s, %zu pieces", name.c_str(), b, P.pieces.size()); } q.left = left; q.was = false;
        // paint: the lines in pieces of about 3 m, so that they follow the ground
        std::vector<std::array<double, 2>> pts; q.strips.clear(); q.cones.clear(); auto node = [&](double x, double z) { const double p[3] = { x, 0, z }; double w[3]; planWorld(q, p, w); pts.push_back({ w[0], w[2] }); return (int)pts.size() - 1; };
        if (s.paint && left) {
            double len = 0; for (auto& l : P.lines) len += hypot(l.b[0] - l.a[0], l.b[1] - l.a[1]); int cross = q.anchored ? 0 : 0; for (auto& p : P.pieces) if (p.step == 0 && s.type == 0 && !s.base) cross++; const int room = PLAN_STRIPS - cross; double each = std::max(2.0, len / std::max(1, room - (int)P.lines.size()));
            for (auto& l : P.lines) { const double L = hypot(l.b[0] - l.a[0], l.b[1] - l.a[1]); const int m = std::max(1, (int)ceil(L / each - 1e-6)); int a = node(l.a[0], l.a[1]); for (int k = 1; k <= m; k++) { const int c = node(l.a[0] + (l.b[0] - l.a[0]) * k / m, l.a[1] + (l.b[1] - l.a[1]) * k / m); if ((int)q.strips.size() < PLAN_STRIPS) q.strips.push_back({ a, c }); a = c; } }
            for (size_t k = 0; k < P.pieces.size(); k++) { const PlanPiece& p = P.pieces[k]; if (p.step || s.type || s.base || q.done[k] || (int)q.strips.size() >= PLAN_STRIPS) continue; const int a = node(p.p[0] - .45, p.p[2] - .45), c = node(p.p[0] + .45, p.p[2] + .45); q.strips.push_back({ a, c }); }
            for (auto& c : P.cones) if ((int)q.cones.size() < PLAN_CONES) q.cones.push_back(node(c[0], c[1]));
        }
        if (s.type == 3 && left) for (int iz = 0; iz < 4; iz++) for (int ix = 0; ix < 6; ix++) node(P.x0 + (P.x1 - P.x0) * (ix + 0.5) / 6, P.z0 + (P.z1 - P.z0) * (iz + 0.5) / 4);      // is the ground level inside it, too
        bool same_ = pts.size() == q.pts.size() && q.h.size() == pts.size(); if (same_) for (size_t k = 0; k < pts.size(); k++) same_ &= hypot(pts[k][0] - q.pts[k][0], pts[k][1] - q.pts[k][1]) < 0.05; if (!same_) q.h.assign(pts.size(), all[i].at[1]); q.pts.swap(pts);
        // light: the next step in amber, with everything the rest in pale blue
        if (s.ghost && left && me && hypot(cw[0] - me[0], cw[2] - me[2]) < far_ + 60) for (size_t k = 0; k < P.pieces.size(); k++) { const PlanPiece& p = P.pieces[k]; if (q.done[k] || (s.ghost == 1 && p.step != q.step)) continue;
            for (auto& pb : planBoxes(*p.part)) { LightBox l; double c[3]; for (int j = 0; j < 3; j++) c[j] = (pb.lo[j] + pb.hi[j]) / 2, l.half[j] = std::max(0.02, (pb.hi[j] - pb.lo[j]) / 2); double w[3]; planWorld(q, p.p, w); SB_World(w, q.yaw + p.yaw, c, l.at); const double C = cos(q.yaw + p.yaw), S = sin(q.yaw + p.yaw), A[9] = { C, 0, -S, 0, 1, 0, S, 0, C }; memcpy(l.axes, A, sizeof A); l.rgba = p.step == q.step ? 0xFFB428FF : 0x78AADCFF; boxes.push_back({ (p.step == q.step ? 0 : 1000) + 5 * p.step + hypot(l.at[0] - me[0], l.at[2] - me[2]) * 0.2, l }); } }
        now_[name] = q;
    }
    sitePlans.swap(now_); std::sort(boxes.begin(), boxes.end(), [](const std::pair<double, LightBox>& a, const std::pair<double, LightBox>& b) { return a.first < b.first; }); if (boxes.size() > LIGHTS_MOST) boxes.resize(LIGHTS_MOST); lightBoxes.clear(); for (auto& b : boxes) lightBoxes.push_back(b.second);
    ReleaseSRWLockExclusive(&planLock);
    AcquireSRWLockExclusive(&panelLock); if (panel.open && panel.kind == 'N') { auto q = sitePlans.find(panel.name); if (q != sitePlans.end()) { panel.doneFor = q->second.set; panel.done.assign(q->second.done.begin(), q->second.done.end()); } panel.stock.clear(); for (auto& r : ready) if (r.second > 0) panel.stock[r.first] = r.second; } ReleaseSRWLockExclusive(&panelLock);
}
static std::vector<LightBox> StageLight();      // stage.h: the part to take next and its place
static void PlanLight() {                                       // every tick. In CZ Site Build's view only: its boxes are seen through that view's camera, so on foot they hang before your eyes; there we draw them ourselves
    if (!SB_Building()) return;
    { const auto v = StageLight(); for (size_t k = 0; k < v.size(); k++) if (LightUp(0x57A1F000u + k, v[k]) < 0) break; }
    static bool told; int r = -2; for (size_t k = 0; k < lightBoxes.size(); k++) { r = LightUp(0x57A10000u + k, lightBoxes[k]); if (r < 0) break; } if (r != -2) lightsDrawn = r;
    if (r == -1 && !told) { told = true; ml->Log(MOD, "site plans: no boxes of light, they need CZ Site Build 1.1.23 or newer"); }
}
// on foot: the piece you look at, over the picture, as the game's camera sees it. The plan itself shows in CZ Site Build's view alone. The kit's code knows that camera, and which piece is to be lit
static volatile DWORD litAt;
extern "C" __declspec(dllexport) int STLG_LitV1(void) { return litAt && GetTickCount() - litAt < 500; }      // 1: light is drawn, so the kit need not move the piece to show it
static void LightFrame() {
    static int (*cam)(double*, double*, float*); static int (*glow)(double*, int); if (!cam) cam = (int (*)(double*, double*, float*))kit_("STL_CameraV1"); if (!glow) glow = (int (*)(double*, int))kit_("STL_GlowV1");
    LightCam c; if (!cam || !cam(c.eye, c.dir, &c.fov)) return; SndEar(c.eye, c.dir, GetTickCount()); if (SB_Building()) return; static bool said; MLImGui g; memset(&g, 0, sizeof g); if (!ml->ImGui || !ml->ImGui(&g)) return; litAt = GetTickCount();
    static double raw[40 * 16]; const int n = glow ? glow(raw, 40) : 0; std::vector<LightBox> piece; for (int k = 0; k < n; k++) { LightBox b; memcpy(b.at, raw + 16 * k, sizeof(double) * 15); b.rgba = (unsigned)raw[16 * k + 15]; piece.push_back(b); }
    for (auto& b : StageLight()) if (hypot(b.at[0] - c.eye[0], b.at[2] - c.eye[2]) < 120) piece.push_back(b);
    static int (*ropes)(double*, int); if (!ropes) ropes = (int (*)(double*, int))kit_("STL_LinesV1"); static double rope[16 * 8]; const int m = ropes ? ropes(rope, 16) : 0; std::vector<LightRope> R; for (int k = 0; k < m; k++) { LightRope q; memcpy(q.a, rope + 8 * k, 24); memcpy(q.b, rope + 8 * k + 3, 24); q.slack = rope[8 * k + 6]; R.push_back(q); } RopeDraw(g, c, R);
    if (!piece.empty()) LightDraw(g, c, {}, piece); if (!said) { said = true; ml->Log(MOD, "light: drawn over the picture, eye %.1f %.1f %.1f, view %.0f degrees", c.eye[0], c.eye[1], c.eye[2], c.fov); }
}
// for the board's script, which can ask the game how high the ground is
static int LuaPlan(void* L) {
    const MLLuau* l = ml->luau; const double x = l->checknumber(L, 1), z = l->checknumber(L, 2); const int k = (int)l->checknumber(L, 3); double px = 0, pz = 0; bool ok = false;
    AcquireSRWLockShared(&planLock); for (auto& q : sitePlans) { auto a = devAt.find(q.first); if (a == devAt.end() || hypot(a->second[0] - x, a->second[2] - z) > 0.5) continue; if (k >= 0 && k < (int)q.second.pts.size()) px = q.second.pts[k][0], pz = q.second.pts[k][1], ok = true; } ReleaseSRWLockShared(&planLock);
    if (!ok) return 0; l->pushnumber(L, px); l->pushnumber(L, pz); return 2;
}
static int LuaGround(void* L) {
    const MLLuau* l = ml->luau; const double x = l->checknumber(L, 1), z = l->checknumber(L, 2), h = l->checknumber(L, 4); const int k = (int)l->checknumber(L, 3); if (!(h > -1e5 && h < 1e5)) return 0;
    AcquireSRWLockExclusive(&planLock); for (auto& q : sitePlans) { auto a = devAt.find(q.first); if (a == devAt.end() || hypot(a->second[0] - x, a->second[2] - z) > 0.5) continue; if (k >= 0 && k < (int)q.second.h.size()) q.second.h[k] = h; } ReleaseSRWLockExclusive(&planLock); return 0;
}
static bool PlanCard(const std::string& n, const std::string& pay, char* title, size_t nt, char* state, size_t ns, char* hint, size_t nh) {
    auto q = sitePlans.find(n); if (q == sitePlans.end() || q->second.set != pay) { snprintf(title, nt, "Site plan"); snprintf(state, ns, "Drawing it up"); return false; }
    const SitePlan& p = q->second; snprintf(title, nt, "Plan: %.40s", p.plan.title.c_str()); snprintf(state, ns, "%.100s", p.say.c_str()); const int all_ = (int)p.plan.pieces.size(); if (p.left) snprintf(hint, nh, p.anchored ? "%d of %d pieces stand" : "%d of %d pieces stand. Lay the first foundation in the paint", all_ - p.left, all_); return true;
}
static void PlanMovers(const Stand& s, int k, std::vector<Mover>& M) {      // the strips and cones wait in the ground under the board
    AcquireSRWLockShared(&planLock); auto o = sitePlans.find(s.name); if (o != sitePlans.end()) { const SitePlan& q = o->second; Mover m; memset(&m, 0, sizeof m); m.f = k; m.base = 0.03;
        for (int j = 0; j < (int)q.strips.size() && j < PLAN_STRIPS; j++) { const int a = q.strips[j][0], b = q.strips[j][1]; if (a >= (int)q.h.size() || b >= (int)q.h.size()) continue; m.anim = 0; m.loc[0] = -0.44 + 0.08 * (j % 12); m.loc[1] = -0.7; m.loc[2] = -0.2 + 0.08 * (j / 12); m.hx = 0.07; m.hy = 0.02; const double d = std::max(0.05, hypot(q.pts[b][0] - q.pts[a][0], q.pts[b][1] - q.pts[a][1])), ex = 0.04 * (q.pts[b][0] - q.pts[a][0]) / d, ez = 0.04 * (q.pts[b][1] - q.pts[a][1]) / d;
            m.a[0] = q.pts[a][0] - ex; m.a[1] = q.h[a] + 0.03; m.a[2] = q.pts[a][1] - ez; m.b[0] = q.pts[b][0] + ex; m.b[1] = q.h[b] + 0.03; m.b[2] = q.pts[b][1] + ez; M.push_back(m); }
        for (int j = 0; j < (int)q.cones.size() && j < PLAN_CONES; j++) { const int c = q.cones[j]; if (c >= (int)q.h.size()) continue; m.anim = 25; m.loc[0] = -0.40 + 0.1 * (j % 9); m.loc[1] = -1.5; m.loc[2] = -0.05 + 0.1 * (j / 9); m.a[0] = q.pts[c][0]; m.a[1] = q.h[c]; m.a[2] = q.pts[c][1]; M.push_back(m); } }
    ReleaseSRWLockShared(&planLock);
}
