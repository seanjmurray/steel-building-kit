// Conveyor sections and pipes that link end to end, the parts that move by themselves, and oil: well, tank, refinery, truck, sale, burner.
#include <array>
#include "show.h"
struct Stand { int i; std::string name, host; char id[16]; double at[3]; float yaw; double R[9]; };      // R: its axes in the world, a row each
static std::vector<Stand> stand; static std::map<std::string, std::array<double, 9>> lean;               // how each really stands, learnt from its drawing: craned pieces are never quite level
struct EndDef { const char* id; double p[3]; int what, side; bool parts; int alongX; };                                // what: 0 belt, 1 pipe; side: which way out; parts: it can draw a joint
static const EndDef ENDDEF[] = {
    { "stl_cv12", { 0, 1.2, -6 }, 0, -1, true, 0 }, { "stl_cv12", { 0, 1.2, 6 }, 0, 1, true, 0 }, { "stl_cv6", { 0, 1.2, -3 }, 0, -1, true, 0 }, { "stl_cv6", { 0, 1.2, 3 }, 0, 1, true, 0 },
    { "stl_belt", { 0, 0.47, -5.95 }, 0, -1, true, 0 }, { "stl_belt", { 0, 0.47, 5.95 }, 0, 1, true, 0 }, { "stl_incline", { 0, 0.39, -6 }, 0, -1, true, 0 }, { "stl_incline", { 0, 6.34, 6 }, 0, 1, true, 0 },
    { "stl_stk", { 0, 1.72, -1.5 }, 0, -1, true, 0 }, { "stl_feed", { 0, 1.1, -5.5 }, 0, -1, false, 0 }, { "stl_feed", { 6.85, 1.1, 0 }, 0, 1, false, 1 }, { "stl_feed", { -6.85, 1.1, 0 }, 0, -1, false, 1 },
    { "stl_pipe", { 0, 0.55, -6 }, 1, -1, true, 0 }, { "stl_pipe", { 0, 0.55, 6 }, 1, 1, true, 0 }, { "stl_pipe6", { 0, 0.55, -3 }, 1, -1, true, 0 }, { "stl_pipe6", { 0, 0.55, 3 }, 1, 1, true, 0 },
    { "stl_pipe_x", { 0, 0.55, -6 }, 1, -1, true, 0 }, { "stl_pipe_x", { 0, 0.55, 6 }, 1, 1, true, 0 },
    { "stl_pipe_b", { 0, 0.18, -6 }, 1, -1, true, 0 }, { "stl_pipe_b", { 0, 0.18, 6 }, 1, 1, true, 0 }, { "stl_pipe_b6", { 0, 0.18, -3 }, 1, -1, true, 0 }, { "stl_pipe_b6", { 0, 0.18, 3 }, 1, 1, true, 0 },
    { "stl_press", { 0, 1.3, -3.7 }, 0, -1, false, 0 }, { "stl_press", { -2.6, 0.6, 0 }, 1, -1, false, 1 },
    { "stl_well_f", { -2.9, 0.55, 3.2 }, 1, -1, false, 1 }, { "stl_well_f", { 2.9, 0.55, 3.2 }, 1, 1, false, 1 },
    { "stl_otank", { 3.5, 0.25, 0 }, 1, 1, false, 1 }, { "stl_otank", { -3.5, 0.25, 0 }, 1, -1, false, 1 }, { "stl_otank", { 0, 0.25, 3.5 }, 1, 1, false, 0 }, { "stl_otank", { 0, 0.25, -3.5 }, 1, -1, false, 0 },
    { "stl_oref_f", { -5.8, 0.55, 0 }, 1, -1, false, 1 }, { "stl_oref_f", { 5.8, 0.55, 0 }, 1, 1, false, 1 }, { "stl_orack_f", { -1.35, 0.55, 0 }, 1, -1, false, 1 }, { "stl_odep_f", { -5.2, 0.55, 0 }, 1, -1, false, 1 }, { "stl_oburn_f", { -5.2, 0.55, 0 }, 1, -1, false, 1 },
    // new ones only here at the end: saved pipe joints hold the numbers of this list
    { "stl_cv24", { 0, 1.2, -12 }, 0, -1, true, 0 }, { "stl_cv24", { 0, 1.2, 12 }, 0, 1, true, 0 }, { "stl_cvr", { 0, 1.2, -6 }, 0, -1, true, 0 }, { "stl_cvr", { 0, 5.2, 6 }, 0, 1, true, 0 }, { "stl_stkb", { 0, 1.72, -2.2 }, 0, -1, true, 0 },
    { "stl_dump", { 0, 1.1, -7.95 }, 0, -1, false, 0 }, { "stl_dump", { 9.95, 1.1, 0 }, 0, 1, false, 1 }, { "stl_dump", { -9.95, 1.1, 0 }, 0, -1, false, 1 },
    { "stl_sort", { 0, 1.5, -3.6 }, 0, -1, false, 0 }, { "stl_sort", { 0, 1.2, 3.7 }, 0, 1, false, 0 }, { "stl_sort", { 3.2, 1.2, 0 }, 0, 1, false, 1 }, { "stl_sell", { 0, 1.3, -3.3 }, 0, -1, false, 0 }, { "stl_hfoot", { 3.5, 1.1, 0 }, 0, 1, false, 1 },
    { "stl_mill", { 0, 1.3, -4.1 }, 0, -1, false, 0 }, { "stl_cast", { 0, 1.3, -5.75 }, 0, -1, false, 0 },
    { "stl_lo_l", { -6.05, 1.3, 0 }, 0, -1, false, 1 }, { "stl_bin", { 0, 0.1, -2.9 }, 0, -1, false, 0 }, { "stl_bin", { 0, 0.1, 2.9 }, 0, 1, false, 0 }, { "stl_lo2_l", { -11.0, 1.3, 0 }, 0, -1, false, 1 } };
static const double REACH = 5, RISE = 3, PIPE_RISE = 6;                       // how far apart two ends may be, along the ground and up
struct End { int s, d; double w[3], out[3], dir[3]; int to, cand;      // dir: the way its belt leaves, slope and all
    std::string key; };         // to: the end it is joined to
static std::vector<End> ends_;
static void ToWorld(const Stand& s, const double* p, double* o) { for (int j = 0; j < 3; j++) o[j] = s.at[j] + p[0] * s.R[j] + p[1] * s.R[3 + j] + p[2] * s.R[6 + j]; }
static bool isStand_(const char* id) { static const char* const IDS[] = { "stl_plan", "stl_cv12", "stl_cv6", "stl_belt", "stl_incline", "stl_stk", "stl_feed", "stl_well_f", "stl_derrick", "stl_pjack", "stl_pipe", "stl_pipe6", "stl_pipe_x", "stl_otank", "stl_oref_f", "stl_oheat", "stl_ocol", "stl_orack_f", "stl_orack", "stl_odep_f", "stl_odep", "stl_oburn_f", "stl_oburn", "stl_pipe_b", "stl_pipe_b6", "stl_press", "stl_load", "stl_cv24", "stl_cvr", "stl_stkb", "stl_dump", "stl_sort", "stl_sell", "stl_hfoot", "stl_sheave", "stl_mill", "stl_fab", "stl_cast", "stl_scale", "stl_scr", "stl_sig", "stl_msg", "stl_dsp", "stl_bcn", "stl_bcn_p", "stl_loc", "stl_wsec1", "stl_wsec2", "stl_cmast", "stl_lo_l", "stl_lo", "stl_lo2_l", "stl_lo2", "stl_scale2", "stl_bin", "stl_shf" }; for (auto p : IDS) if (!strcmp(p, id)) return true; for (auto& p : SHOWS) if (!strcmp(p.id, id)) return true; return false; }
static bool isStand(const char* id) {                          // asked for every piece: remembered by name
    static struct { char id[40]; signed char is; } memo[2048]; unsigned h = 2166136261u; for (const char* c = id; *c; c++) h = (h ^ (unsigned char)*c) * 16777619u;
    for (unsigned k = 0; k < 8; k++) { auto& m = memo[(h + k) & 2047]; if (m.is && !strcmp(m.id, id)) return m.is > 0; if (!m.is) { const bool is = isStand_(id); if (strlen(id) < sizeof m.id) { strcpy(m.id, id); m.is = is ? 1 : -1; } return is; } }
    return isStand_(id);
}
// ---- pipe joints are bolted by hand: which end is bolted to which, by name
static std::map<std::string, std::string> jointOf; static std::map<std::string, int> wanted; static std::map<std::string, bool> metEnd; static bool adopt;      // shared: a guest whose game gets the host's state
#include "net.h"
static Link link_;      //      // wanted: what the saved game says; adopt: a site from before joints were bolted keeps its pipelines
struct JointPt { double at[3]; bool on; std::string a, b; }; static std::vector<JointPt> jointPts;
static int hash_(const std::string& t) { unsigned h = 2166136261u; for (char c : t) h = (h ^ (unsigned char)c) * 16777619u; return (int)(h % 999983) + 1; }
static void join_(const std::string& a, const std::string& b) { jointOf[a] = b; jointOf[b] = a; }
static void part_(const std::string& a) { auto i = jointOf.find(a); if (i == jointOf.end()) return; jointOf.erase(i->second); jointOf.erase(a); }
static void Stands(int n, const std::vector<signed char>& ok) {
    stand.clear(); ends_.clear();
    for (int i = 0; i < n; i++) if (!all[i].moving && ok[i] == 1 && isStand(all[i].id)) {
        Stand s; s.i = i; s.name = all[i].name; s.host = hostOf[i] >= 0 ? all[hostOf[i]].name : ""; snprintf(s.id, sizeof s.id, "%s", all[i].id); memcpy(s.at, all[i].at, sizeof s.at); s.yaw = all[i].yaw;
        const double C = cos(s.yaw), S = sin(s.yaw), level_[9] = { C, 0, -S, 0, 1, 0, S, 0, C }; memcpy(s.R, level_, sizeof s.R);
        AcquireSRWLockShared(&drawLock); auto l = lean.find(s.name); if (l != lean.end() && l->second[0] * C - l->second[2] * S > 0.95) memcpy(s.R, l->second.data(), sizeof s.R); ReleaseSRWLockShared(&drawLock);
        stand.push_back(s);
    }
    std::sort(stand.begin(), stand.end(), [](const Stand& a, const Stand& b) { return a.name < b.name; });      // the same in every player's game
    for (int k = 0; k < (int)stand.size(); k++) for (int d = 0; d < (int)(sizeof ENDDEF / sizeof *ENDDEF); d++) if (!strcmp(ENDDEF[d].id, stand[k].id)) {
        End e; e.s = k; e.d = d; e.to = e.cand = -1; e.key = stand[k].name + "~" + std::to_string(d);      // never a number sign: a settings file is cut there
        ToWorld(stand[k], ENDDEF[d].p, e.w); const int row = ENDDEF[d].alongX ? 0 : 6; for (int j = 0; j < 3; j++) e.out[j] = ENDDEF[d].side * stand[k].R[row + j]; { const double sl = !strncmp(stand[k].id, "stl_stk", 7) ? 0.42 : !strcmp(stand[k].id, "stl_cvr") ? 1 / 3.0 : !strcmp(stand[k].id, "stl_incline") ? 0.4958 : 0, L = sqrt(1 + sl * sl); for (int j = 0; j < 3; j++) e.dir[j] = (e.out[j] + ENDDEF[d].side * sl * stand[k].R[3 + j]) / L; } ends_.push_back(e);
    }
    struct Pair { int a, b; double d; }; std::vector<Pair> P; std::unordered_map<long long, std::vector<int>> at;
    auto key = [](double x, double z) { return (long long)floor(x / REACH) * 1000003ll + (long long)floor(z / REACH); };
    for (int b = 0; b < (int)ends_.size(); b++) {
        End& B = ends_[b];
        for (int u = -1; u <= 1; u++) for (int v = -1; v <= 1; v++) { auto c = at.find(key(B.w[0] + u * REACH, B.w[2] + v * REACH)); if (c != at.end()) for (int a : c->second) {
            const End& A = ends_[a]; const EndDef &p = ENDDEF[A.d], &q = ENDDEF[B.d]; if (A.s == B.s || p.what != q.what || !(p.parts || q.parts)) continue;
            const double d[3] = { B.w[0] - A.w[0], B.w[1] - A.w[1], B.w[2] - A.w[2] }, h = hypot(d[0], d[2]); if (h > REACH || fabs(d[1]) > (p.what ? PIPE_RISE : RISE)) continue;
            if (h > 0.8 && (d[0] * A.out[0] + d[2] * A.out[2] < -0.35 * h || d[0] * B.out[0] + d[2] * B.out[2] > 0.35 * h)) continue;      // never back through itself
            P.push_back({ a, b, h + fabs(d[1]) });
        } }
        at[key(B.w[0], B.w[2])].push_back(b);
    }
    std::stable_sort(P.begin(), P.end(), [](const Pair& a, const Pair& b) { return a.d < b.d; });
    auto twice = [&](const End& A, const End& B) { for (auto& e : ends_) if (e.s == A.s && ((e.to >= 0 && ends_[e.to].s == B.s) || (e.cand >= 0 && ends_[e.cand].s == B.s))) return true; return false; };
    for (auto& e : ends_) if (ENDDEF[e.d].what == 1 && !metEnd.count(e.key)) { metEnd[e.key] = true; int v; if (isHost && Recall("pipe_joints", e.key.c_str(), e.w, &v)) wanted[e.key] = v; }
    for (auto& p : P) {                                        // what is bolted stays bolted while the ends are in reach
        End &A = ends_[p.a], &B = ends_[p.b]; if (ENDDEF[A.d].what != 1 || A.to >= 0 || B.to >= 0) continue; auto j = jointOf.find(A.key);
        auto wa = wanted.find(A.key), wb = wanted.find(B.key); const bool saved = (wa != wanted.end() && wa->second == hash_(B.key)) || (wb != wanted.end() && wb->second == hash_(A.key));
        if (saved) { wanted.erase(A.key); wanted.erase(B.key); if (j == jointOf.end() && !jointOf.count(B.key)) join_(A.key, B.key), j = jointOf.find(A.key); }
        if (j != jointOf.end() && j->second == B.key) A.to = p.b, B.to = p.a;
    }
    for (auto& p : P) {
        End &A = ends_[p.a], &B = ends_[p.b]; if (A.to >= 0 || B.to >= 0 || A.cand >= 0 || B.cand >= 0 || twice(A, B)) continue;
        if (ENDDEF[A.d].what != 1 || (!isHost && !shared)) { A.to = p.b, B.to = p.a; continue; }      // belts close by themselves; a guest's game cannot know what is bolted
        if (adopt && isHost) { part_(A.key); part_(B.key); join_(A.key, B.key); A.to = p.b, B.to = p.a; continue; }
        A.cand = p.b, B.cand = p.a;
    }
    if (isHost) for (auto it = jointOf.begin(); it != jointOf.end();) { bool there = false; for (auto& e : ends_) there |= e.to >= 0 && e.key == it->first; if (there) ++it; else it = jointOf.erase(it); }      // pulled apart
    std::vector<JointPt> J; for (int k = 0; k < (int)ends_.size(); k++) { const End& e = ends_[k]; const int o = e.to >= 0 ? e.to : e.cand; if (ENDDEF[e.d].what != 1 || o <= k) continue; JointPt q; for (int j = 0; j < 3; j++) q.at[j] = (e.w[j] + ends_[o].w[j]) / 2; q.on = e.to >= 0; q.a = e.key; q.b = ends_[o].key; J.push_back(q); }
    jointPts.swap(J);
}
static int nearJoint(const double* at, double reach_, bool open) { int best = -1; double d = reach_; for (int k = 0; k < (int)jointPts.size(); k++) { const JointPt& q = jointPts[k]; if ((open && q.on) || fabs(q.at[1] - at[1]) > 4) continue; const double x = flat(q.at, at); if (x < d) d = x, best = k; } return best; }
// for the kit: is there a pipe joint here that the bolt key belongs to
extern "C" __declspec(dllexport) int STLG_JointV1(const double* at, double reach_, int open) { return (isHost || shared) && nearJoint(at, reach_, open != 0) >= 0; }
static void KeepJoints(); static bool quiet;                   // quiet: a guest did it, and gets the note
static void Toggle(int k) { JointPt q = jointPts[k]; if (q.on) part_(q.a); else { part_(q.a); part_(q.b); join_(q.a, q.b); } wanted.erase(q.a); wanted.erase(q.b); jointPts[k].on = !q.on; for (auto& e : ends_) for (int j = 0; j < (int)ends_.size(); j++) if ((e.key == q.a && ends_[j].key == q.b) || (e.key == q.b && ends_[j].key == q.a)) e.to = q.on ? -1 : j, e.cand = q.on ? j : -1; if (!quiet) ml->Toast(q.on ? "Pipe joint opened" : "Pipe joint bolted"); KeepJoints(); }
static void KeepJoints() {                                     // one entry for each joint; those of other saves are left alone
    std::map<std::string, const End*> mine; for (auto& e : ends_) mine[e.key] = &e; std::string out; size_t from = 0;
    const std::string had = LongGet(ml, MOD, "pipe_joints"); std::vector<std::string> keep;
    while (from < had.size()) { size_t c = had.find(',', from); if (c == std::string::npos) c = had.size(); const std::string t = had.substr(from, c - from); from = c + 1; const size_t at = t.rfind('@'); if (at == std::string::npos) continue; int x, z, v; if (sscanf(t.c_str() + at + 1, "%d.%d=%d", &x, &z, &v) != 3 || !v) continue; if (wanted.count(t.substr(0, at))) { keep.push_back(t); continue; } auto m = mine.find(t.substr(0, at)); if (m != mine.end() && hypot(x - m->second->w[0], z - m->second->w[2]) < 12) continue; keep.push_back(t); }
    std::vector<std::string> now; for (auto& e : ends_) if (e.to >= 0 && ENDDEF[e.d].what == 1 && e.key < ends_[e.to].key) { char b[160]; snprintf(b, sizeof b, "%s@%d.%d=%d", e.key.c_str(), (int)lround(e.w[0]), (int)lround(e.w[2]), hash_(ends_[e.to].key)); now.push_back(b); }
    size_t len = 0; for (auto& t : now) len += t.size() + 1; size_t old = 0; for (auto& t : keep) old += t.size() + 1; size_t skip = 0; while (skip < keep.size() && len + old > 22000) old -= keep[skip++].size() + 1;
    for (size_t k = skip; k < keep.size(); k++) out += (out.empty() ? "" : ",") + keep[k]; for (auto& t : now) out += (out.empty() ? "" : ",") + t;
    if (out.empty()) out = "none@0.0=0"; static std::string last; if (out != last || had.empty()) { last = out; LongSet(ml, MOD, "pipe_joints", out); }
}
// the belts from a feed: every running stacker its line leads to, and the way there
static int mayOf(Id id); static int mine(); static bool OnNow(const std::string& name);
static std::string noPower(const std::string& n) { auto q = starved.find(n); if (q == starved.end()) return "Needs power: a wooden line pole within 40 m"; char b[96]; snprintf(b, sizeof b, "No power left on its line. It needs %.3g MW", q->second); return b; }
#include "make.h"
#include "quarry.h"
#include <functional>
#include "weigh.h"
// ---- parts of the pieces' own models that the code puts somewhere else: each is known by where it sits in its piece
static double eye_[3] = { 1e9, 0, 0 };                          // where the player stands
struct Mover { int f; double loc[3]; int anim; double a[3], b[3], hx, hy, ox, base; int axis; double ta[3], tb[3], from; };      // ta, tb: the way a curve leaves a and comes in at b; from: which share of it
static const int CURVE = 5;                                    // pieces of a curve that one belt end draws, and as many of the load
static void Bend(const double* a, const double* b, const double* ta, const double* tb, double t, double* p) { const double t2 = t * t, t3 = t2 * t, h1 = 2 * t3 - 3 * t2 + 1, h2 = t3 - 2 * t2 + t, h3 = 3 * t2 - 2 * t3, h4 = t3 - t2; for (int j = 0; j < 3; j++) p[j] = h1 * a[j] + h2 * ta[j] + h3 * b[j] + h4 * tb[j]; }      // anim 0: a stretched from a to b; 1 beam, 2 crank, 3 rod, 4 pitman, 5 hoist, 6 moved up by hx, 7 flame
static const double PRESS_REACH = 30;                          // a press fills the loaders this near
struct Frame { std::string name; double at[3], R[9]; bool seen; };
static std::vector<Mover> movers; static std::vector<Frame> frames; static std::unordered_map<long long, std::vector<int>> moverCells, frameCells;
static std::map<std::string, double> gaugeOf; static std::map<std::string, bool> flameOn, drilling;      // what the oil side wants shown
static std::vector<std::array<double, 4>> deckAt;              // bridge deck slabs and rails: where, and how far from there they still are
static void PlanMovers(const Stand& s, int k, std::vector<Mover>& M);
static void Movers() {
    std::vector<Mover> M; std::vector<Frame> F; for (auto& s : stand) { Frame f; f.name = s.name; memcpy(f.at, s.at, sizeof f.at); memcpy(f.R, s.R, sizeof f.R); f.seen = false; F.push_back(f); }
    for (int k = 0; k < (int)ends_.size(); k++) {
        const End& e = ends_[k]; const EndDef& d = ENDDEF[e.d]; if (e.to < 0 || !d.parts) continue; const End& o = ends_[e.to]; if (d.what && ENDDEF[o.d].parts && e.to < k) continue;      // one of the two draws it
        double L = 0; for (int j = 0; j < 3; j++) L += (o.w[j] - e.w[j]) * (o.w[j] - e.w[j]); L = sqrt(L);
        Mover m; memset(&m, 0, sizeof m); m.f = e.s; m.base = 0.03;
        if (d.what) for (int c = 0; c < (L < 0.25 ? 1 : 2); c++) {      // the bolted couplings, drawn twice the size they are hidden in
            Mover q = m; q.loc[0] = 0; q.loc[1] = d.p[1]; q.loc[2] = d.p[2] - d.side * (0.9 + 0.35 * c); q.hx = q.hy = 0.06; for (int j = 0; j < 3; j++) { const double u = L < 0.25 ? e.out[j] : (o.w[j] - e.w[j]) / L, at_ = L < 0.25 ? (e.w[j] + o.w[j]) / 2 : c ? o.w[j] - u * 0.12 : e.w[j] + u * 0.12; q.a[j] = at_ - u * 0.06; q.b[j] = at_ + u * 0.06; } M.push_back(q); }
        if (L < 0.1 && (d.what || -(e.dir[0] * o.dir[0] + e.dir[1] * o.dir[1] + e.dir[2] * o.dir[2]) > 0.995)) continue; L = std::max(L, 0.02);
        for (int j = 0; j < 3; j++) { const double over = (o.w[j] - e.w[j]) / L * (d.what ? 0.02 : 0.06); m.a[j] = e.w[j] - over; m.b[j] = o.w[j] + over; }
        if (d.what) { m.loc[0] = 0; m.loc[1] = d.p[1]; m.loc[2] = d.p[2] - d.side * 0.4; m.base = 0.1; m.hx = m.hy = 0.2; M.push_back(m); continue; }
        // two belt ends draw half of the curve each; beside a chute one draws all of it. Both work it out from the same end
        const bool both = ENDDEF[o.d].parts, first = !both || k < e.to; const End &A = first ? e : o, &B = first ? o : e; const int N = both ? 2 * CURVE : CURVE; Mover q = m;
        double facing = 0, ha = hypot(A.dir[0], A.dir[2]) * hypot(B.dir[0], B.dir[2]); if (ha > 0.01) facing = std::max(0.0, -(A.dir[0] * B.dir[0] + A.dir[2] * B.dir[2]) / ha); const double pull = (1.12 - 0.40 * pow(facing, 8)) * L;      // straight on: an even slope up or down, not a step
        double turned = 0; for (int j = 0; j < 3; j++) turned -= A.dir[j] * B.dir[j]; const double back = L < 0.7 && turned < 0.995 ? 0.35 : 0.03;      // ends that touch at an angle: start inside the belts, or a wedge stays open
        for (int j = 0; j < 3; j++) { q.a[j] = A.w[j] - A.dir[j] * back; q.b[j] = B.w[j] - B.dir[j] * back; q.ta[j] = A.dir[j] * (pull + 2 * back); q.tb[j] = -B.dir[j] * (pull + 2 * back); }
        if (back > 0.1) q.a[1] += 0.012, q.b[1] += 0.012;
        auto way = [&](const End& x) { auto c = carrying.find(stand[x.s].name); return c != carrying.end() && c->second.second > 0 ? c->second.first * ENDDEF[x.d].side : 0; };      // 1: out at this end
        const int wa = way(A), wb = way(B), flow = wa ? wa : -wb;
        for (int c = 0; c < CURVE; c++) for (int load = 0; load < (flow ? 2 : 1); load++) {
            const int at = first ? c : N - 1 - c; Mover p = q; p.anim = load ? 17 : 16; p.loc[0] = -0.25 + 0.1 * c; p.loc[1] = d.p[1] - 0.2; p.loc[2] = d.p[2] - d.side * (load ? 0.47 : 0.35); p.from = (double)at / N; p.hx = 1.0 / N; p.ox = load ? flow * 1.6 / std::max(0.4, L) : 0; M.push_back(p);
        }
    }
    auto add = [&](int f, double x, double y, double z, int anim, double v) { Mover m; memset(&m, 0, sizeof m); m.f = f; m.loc[0] = x; m.loc[1] = y; m.loc[2] = z; m.anim = anim; m.hx = v; m.base = 0.03; M.push_back(m); };
    std::map<std::string, int> power; bool winding = false; for (auto& q : nodes) { power[q.name] = ((q.user && q.on) || (q.kind == K_GENSET && busy_.count(q.name)) ? 1 : 0) | (q.wired ? 2 : 0); winding |= q.user && q.on && !strcmp(q.user->id, "stl_winder"); }
    static std::unordered_map<std::string, std::vector<const ShowDef*>> shows; if (shows.empty()) for (auto& d : SHOWS) shows[d.id].push_back(&d);
    for (int k = 0; k < (int)stand.size(); k++) {
        const Stand& s = stand[k]; auto sh = shows.find(s.id); const int pw = sh != shows.end() && power.count(s.name) ? power[s.name] : 0;
        if (sh != shows.end()) for (const ShowDef* d : sh->second) {
            bool on = d->when == 0 || (d->when == 1 && pw & 1) || (d->when == 3 && winding) || (d->when == 4 && pw & 2);
            if (d->when == 2) for (auto& t : stations) on |= flat(t.at, s.at) < 20 && t.load > 0.1;
            if (d->when == 6) on = busy_.count(s.name) != 0;
            if (d->when == 7) { auto g = flameOn.find(s.host); on = g != flameOn.end() && g->second; }
            if (d->when == 8) { on = false; for (auto& h : hvLive) on |= hypot(h[0] - s.at[0], h[2] - s.at[2]) < 1.5; }
            if (d->when == 5) { auto w = wheelDepth.find(s.host); on = w == wheelDepth.end() ? !isHost && !shared : w->second > 0.05; }
            if (!strcmp(s.id, "stl_derrick")) on = drilling.count(s.host) && drilling[s.host];
            if (!on) continue; Mover m; memset(&m, 0, sizeof m); m.f = k; memcpy(m.loc, d->p, sizeof m.loc); m.anim = d->kind; m.axis = d->axis; m.hx = d->speed; memcpy(m.a, d->half, sizeof m.a); memcpy(m.b, d->off, sizeof m.b); m.base = 0.03; if (d->kind == 21 && d->p[1] + d->off[1] > 6) if (const double e = flueEnd(s.id, s.name, s.at)) m.b[1] += e - flueOf(s.id)->top; M.push_back(m);
        }
        if (const double e = flueEnd(s.id, s.name, s.at)) {   // its chimney goes on through the roof, with a collar where it comes out
            const Flue& f = *flueOf(s.id); const double roof = roofTop_[s.name] - s.at[1], z[2][3] = { { f.top - 0.3, e, f.r }, { roof - 0.06, roof + 0.16, f.r + 0.16 } }; for (int c = 0; c < 2; c++) { Mover m; memset(&m, 0, sizeof m); m.f = k; m.base = 0.03; m.hx = m.hy = z[c][2]; const double a_[3] = { f.x, z[c][0], f.z }, b_[3] = { f.x, z[c][1], f.z }; m.loc[0] = (f.id[4] == 'm' ? -2.5 : 0.2) + 0.12 * c; m.loc[1] = f.id[4] == 'm' ? 2.6 : 2.4; m.loc[2] = f.id[4] == 'm' ? 2.95 : -0.6; ToWorld(s, a_, m.a); ToWorld(s, b_, m.b); if (z[c][1] > z[c][0] + 0.05) M.push_back(m); } }
        if (!strcmp(s.id, "stl_sig") || !strcmp(s.id, "stl_msg") || !strcmp(s.id, "stl_dsp") || !strncmp(s.id, "stl_bcn", 7) || !strcmp(s.id, "stl_loc") || !strcmp(s.id, "stl_shf") || loLegs(s.id)) { std::vector<Lamp> L; Lamps(s, power.count(s.name) && power[s.name] & 1, L); for (auto& l : L) { Mover m; memset(&m, 0, sizeof m); m.f = k; m.anim = 19; m.base = 0.03; m.ox = l.angle; m.from = l.rate; for (int j = 0; j < 3; j++) m.loc[j] = l.loc[j], m.a[j] = l.half[j], m.b[j] = l.to[j] - l.loc[j]; M.push_back(m); } }
        if (!strcmp(s.id, "stl_plan")) PlanMovers(s, k, M);
        if (!strcmp(s.id, "stl_cmast")) for (int j = 0; j < 8; j++) {      // a cable for each piece of deck it can reach, four each way
            const double g = j % 2 ? 1 : -1, z = 5.4 + 4.2 * (j / 2); double best = 2.2; const double top[3] = { 0, 12.5 - 0.75 * (3 - j / 2), g * 0.4 }; double foot[3] = { 0, 0.05, g * z }, w[3]; ToWorld(s, foot, w); bool there = false;
            for (auto& d : deckAt) if (hypot(d[0] - w[0], d[2] - w[2]) < d[3] && fabs(d[1] - (s.at[1] - 0.25)) < best) best = fabs(d[1] - (s.at[1] - 0.25)), there = true; if (!there || best > 0.8) continue;
            Mover m; memset(&m, 0, sizeof m); m.f = k; m.base = 0.03; m.hx = m.hy = 0.035; m.loc[1] = 3.0 + j / 2; m.loc[2] = j % 2 ? 0.1 : -0.1; ToWorld(s, top, m.a); memcpy(m.b, w, sizeof w); M.push_back(m); }
        if (!strcmp(s.id, "stl_scr") && power.count(s.name) && power[s.name] & 1) Board(s, [&](const double* loc, const double* to, const double* half) { Mover m; memset(&m, 0, sizeof m); m.f = k; m.anim = 9; m.base = 0.03; for (int j = 0; j < 3; j++) m.loc[j] = loc[j], m.a[j] = half[j], m.b[j] = to[j] - loc[j]; M.push_back(m); });
        if (const Mouth* q = mouthOf(s.id)) if (bins.count(s.name)) {      // its spout: short, and let down while it fills a truck
            auto po = pours.find(s.name); const bool wide_ = q->big == 1 || (po != pours.end() && po->second.wide), down = bins[s.name].st == 1 && bins[s.name].box.empty() && bins[s.name].t > 0; const double foot = q->ground + (down ? wide_ ? 8.4 : q->y - 0.1 : q->big == 1 ? 9.35 : 5.85), fat = wide_ ? 1.75 : 1, a_[3] = { 0, q->top, q->z }, e_[3] = { 0, std::min(foot, q->top - 0.15), q->z }; const int kd = q->big == 1 ? 3 : !strcmp(s.id, "stl_lo_l") ? 0 : !strcmp(s.id, "stl_bin") ? 1 : 2; static const double HID[4][3] = { { -5.3, 2.0, 0 }, { 1.8, 0.5, 1.8 }, { 0, 0.2, 0 }, { -9.9, 2.4, 0 } };
            for (int c = 0; c < 2; c++) { Mover m; memset(&m, 0, sizeof m); m.f = k; m.base = 0.03; memcpy(m.loc, HID[kd], sizeof m.loc); if (kd == 2) m.loc[0] += 0.3 * c; else m.loc[1] += 0.3 * c; m.hx = m.hy = fat * (c ? 0.46 : 0.36); double t_[3] = { 0, c ? std::max(e_[1] + 0.1, a_[1] - 0.5) : e_[1], q->z }; ToWorld(s, a_, m.a); ToWorld(s, t_, m.b); M.push_back(m); } }
        if (!strcmp(s.id, "stl_sheave")) { const Stand* w_ = 0; double best = 40; for (auto& t : stand) if (!strcmp(t.id, "stl_winder") && flat(t.at, s.at) < best) best = flat(t.at, s.at), w_ = &t;
            if (w_) for (int c = 0; c < 2; c++) { double to[3], l[3]; const double drum[3] = { c ? 0.45 : -0.45, 2.05, 0.4 }; ToWorld(*w_, drum, to); Local(s.at, s.yaw, to, l); const double side = l[2] < 0 ? -1 : 1, from[3] = { c ? 0.55 : -0.55, 3.4 + 1.2 * 0.75, side * 1.2 * 0.66 }; Mover m; memset(&m, 0, sizeof m); m.f = k; m.base = 0.03; m.hx = m.hy = 0.028; m.loc[0] = c ? 0.1 : -0.1; m.loc[1] = 2.62; ToWorld(s, from, m.a); memcpy(m.b, to, sizeof to); M.push_back(m); } }
        if (!strcmp(s.id, "stl_press")) {                      // its covered gallery, up to the nearest loader's silo
            const Stand* l = NULL; double best = PRESS_REACH; for (auto& t : stand) if (!strcmp(t.id, "stl_load") && flat(t.at, s.at) < best) best = flat(t.at, s.at), l = &t;
            if (l) { const double from[3] = { 0, 4.0, 0.3 }, into[3] = { 0, 9.0, 0 }; double a[3], b[3]; ToWorld(s, from, a); ToWorld(*l, into, b); static const double W[3][2] = { { 0.5, 0.45 }, { 0.515, 0.07 }, { 0.2, 0.47 } };
                for (int c = 0; c < 3; c++) { Mover m; memset(&m, 0, sizeof m); m.f = k; m.loc[0] = -0.3 + 0.3 * c; m.loc[1] = 3.0; m.loc[2] = -0.6; m.base = 0.03; memcpy(m.a, a, sizeof a); memcpy(m.b, b, sizeof b); m.hx = W[c][0]; m.hy = W[c][1]; M.push_back(m); }
                for (int c = 0; c < 8; c++) { Mover m; memset(&m, 0, sizeof m); m.f = k; m.base = 0.03; m.loc[0] = -0.3 + 0.1 * (c % 7); m.loc[1] = 2.75 - 0.12 * (c / 7); m.loc[2] = -0.6; m.hx = 0.56; m.hy = 0.51; double L = 0; for (int j = 0; j < 3; j++) L += (b[j] - a[j]) * (b[j] - a[j]); L = sqrt(L); const double t = (c + 0.9) / 8.8, h = 0.05 / std::max(1.0, L); for (int j = 0; j < 3; j++) m.a[j] = a[j] + (b[j] - a[j]) * (t - h), m.b[j] = a[j] + (b[j] - a[j]) * (t + h); M.push_back(m); } }
        }
        if (!strcmp(s.id, "stl_pjack")) { bool on = false; for (auto& q : nodes) on |= q.user && q.on && q.name == s.name; auto dr = drilling.find("?" + s.host); if (dr != drilling.end()) on &= dr->second;
            if (on) { add(k, 0, 4.2, 0.2, 1, 0); add(k, 0, 1.9, -2.6, 2, 0); add(k, 0, 2.2, 3.2, 3, 0); add(k, -0.62, 3.05, -2.15, 4, 0); add(k, 0.62, 3.05, -2.15, 4, 0); } }
        if (!strcmp(s.id, "stl_derrick") && drilling.count(s.host) && drilling[s.host]) add(k, 0, 9.6, 0, 5, 0);
        if (!strcmp(s.id, "stl_otank")) { auto g = gaugeOf.find(s.name); if (g != gaugeOf.end() && g->second > 0.002) add(k, 3.0 * cos(0.6) + 0.2, 0.3, 3.0 * sin(0.6) + 0.1, 6, 3.6 * g->second); }
    }
    std::unordered_map<long long, std::vector<int>> C, B;
    auto spread = [](std::unordered_map<long long, std::vector<int>>& c, const double* w, int v) { long long had[4]; int m = 0; for (int g = 0; g < 4; g++) { const long long k = cell(w[0] + (g & 1 ? 0.2 : -0.2), w[2] + (g & 2 ? 0.2 : -0.2)); bool dup = false; for (int j = 0; j < m; j++) dup |= had[j] == k; if (!dup) { had[m++] = k; c[k].push_back(v); } } };
    for (int k = 0; k < (int)M.size(); k++) { double w[3]; ToWorld(stand[M[k].f], M[k].loc, w); spread(C, w, k); }
    for (int k = 0; k < (int)F.size(); k++) spread(B, F[k].at, k);
    AcquireSRWLockExclusive(&drawLock);
    for (auto& f : frames) if (f.seen) { std::array<double, 9> r; memcpy(r.data(), f.R, sizeof f.R); lean[f.name] = r; }
    if (lean.size() > 6000) lean.clear();
    movers.swap(M); frames.swap(F); moverCells.swap(C); frameCells.swap(B); DrawMap(); ReleaseSRWLockExclusive(&drawLock);
}
// true: this one is a moved part, and X, Y, Z, to say where it goes. Called with the draw lock held
static bool Moved(const float* A, const double* p, double* X, double* Y, double* Z, double* to) {
    const int s = rowsOrColumns == 2 ? 4 : 1, o = rowsOrColumns == 2 ? 1 : 4; const long long c = cell(p[0], p[2]);
    auto fc = frameCells.find(c);
    if (fc != frameCells.end() && rowsOrColumns) for (int k : fc->second) {              // the piece itself: how does it stand
        Frame& f = frames[k]; if (fabs(p[0] - f.at[0]) > 0.02 || fabs(p[1] - f.at[1]) > 0.02 || fabs(p[2] - f.at[2]) > 0.02) continue;
        double R[9], dot = 0; for (int a = 0; a < 3; a++) for (int j = 0; j < 3; j++) R[a * 3 + j] = A[a * o + j * s];
        bool unit = true; for (int a = 0; a < 3; a++) { double L = 0; for (int j = 0; j < 3; j++) L += R[a * 3 + j] * R[a * 3 + j]; unit &= fabs(L - 1) < 0.01; } for (int j = 0; j < 3; j++) dot += R[6 + j] * f.R[6 + j];
        if (unit && dot > 0.95 && R[4] > 0.9) { memcpy(f.R, R, sizeof R); f.seen = true; }
    }
    auto mc = moverCells.find(c); if (mc == moverCells.end()) return false;
    for (int k : mc->second) {
        const Mover& m = movers[k]; const Frame& f = frames[m.f]; const double d[3] = { p[0] - f.at[0], p[1] - f.at[1], p[2] - f.at[2] }; double l[3]; for (int a = 0; a < 3; a++) l[a] = d[0] * f.R[a * 3] + d[1] * f.R[a * 3 + 1] + d[2] * f.R[a * 3 + 2];
        if (fabs(l[0] - m.loc[0]) > 0.035 || fabs(l[1] - m.loc[1]) > 0.1 || fabs(l[2] - m.loc[2]) > 0.035) continue;
        double lx[3] = { 1, 0, 0 }, ly[3] = { 0, 1, 0 }, lz[3] = { 0, 0, 1 }, t[3] = { m.loc[0], m.loc[1], m.loc[2] };
        const double T = GetTickCount() * 0.001, phi = fmod(T * 1.15 + f.at[0] * 0.37, 2 * PI) , up = -0.7 * cos(phi) / 2.6;
        auto stretch = [&](const double* a, const double* b, double hx, double hy, double side) {
            double L = 0; for (int j = 0; j < 3; j++) Z[j] = b[j] - a[j], L += Z[j] * Z[j]; L = sqrt(L); double u[3] = { Z[0] / L, Z[1] / L, Z[2] / L }; const double h = hypot(u[0], u[2]);
            if (h < 0.02) { for (int j = 0; j < 3; j++) X[j] = f.R[j]; } else { X[0] = u[2] / h; X[1] = 0; X[2] = -u[0] / h; }
            Y[0] = u[1] * X[2] - u[2] * X[1]; Y[1] = u[2] * X[0] - u[0] * X[2]; Y[2] = u[0] * X[1] - u[1] * X[0];
            for (int j = 0; j < 3; j++) { to[j] = (a[j] + b[j]) / 2 + X[j] * side; X[j] *= hx / m.base; Y[j] *= hy / m.base; Z[j] *= 0.5 / m.base; } };
        if (m.anim == 16 || m.anim == 17) {                    // a length of the curve; the load runs along it
            double t0 = m.from, t1 = m.from + m.hx, fade = 1; if (m.anim == 17) { const double c = fmod(m.from + m.hx / 2 + m.ox * fmod(T, 1000.0) + 1000.0 * 64, 1.0), h = std::min(m.hx * 0.52, std::max(0.004, std::min(c, 1 - c))); t0 = c - h; t1 = c + h; fade = 0.9 + 0.35 * fabs(sin(m.from * 40)); }
            double p0[3], p1[3]; Bend(m.a, m.b, m.ta, m.tb, t0, p0); Bend(m.a, m.b, m.ta, m.tb, t1, p1); double L = 0; for (int j = 0; j < 3; j++) L += (p1[j] - p0[j]) * (p1[j] - p0[j]); L = sqrt(L); if (L < 1e-4) return false;
            const double over = m.anim == 16 ? 0.035 / L : 0; for (int j = 0; j < 3; j++) { const double u = p1[j] - p0[j]; p0[j] -= u * over; p1[j] += u * over; }      // a little over each other, or the outside of a bend opens
            stretch(p0, p1, 0.3, 0.3 * fade, 0); return true;
        }
        if (m.anim == 21) {                                    // smoke, steam and dust: up from where it leaves, wider, off with the wind
            const int n = std::max(1, m.axis % 100), k_ = m.axis / 100; const double u = fmod(T / m.hx + (double)k_ / n + f.at[0] * 0.13, 1.0); double R = m.a[0] + (m.a[1] - m.a[0]) * u; if (u > 0.65) R *= (1 - u) / 0.35; if (u < 0.1) R *= u / 0.1; R = std::max(0.004, R) / 0.03;
            const double rise = m.a[2] * u * (1.5 - 0.5 * u), blow = (0.5 + 0.55 * m.a[2]) * (0.4 + windNow) * u * u; for (int j = 0; j < 3; j++) { to[j] = f.at[j]; for (int a = 0; a < 3; a++) to[j] += (m.loc[a] + m.b[a]) * f.R[a * 3 + j]; X[j] = j == 0 ? R : 0; Y[j] = j == 1 ? R : 0; Z[j] = j == 2 ? R : 0; }
            to[0] += cos(WindDir()) * blow + 0.12 * R * 0.03 * sin(k_ * 2.4 + 5 * u); to[1] += rise; to[2] += sin(WindDir()) * blow + 0.12 * R * 0.03 * cos(k_ * 2.4 + 5 * u); return true;
        }
        if (m.anim == 26) {                                    // a tongue of flame: broad where it leaves, licking up, drawn out and gone
            const int n = std::max(1, m.axis % 100), k_ = m.axis / 100; const double u = fmod(T / m.hx * (1 + 0.07 * (k_ % 3)) + (double)k_ / n, 1.0), swell = (u < 0.18 ? 0.55 + 2.5 * u : pow((1 - u) / 0.82, 0.8)), w_ = std::max(0.004, m.a[0] * swell) / 0.03, tall = w_ * (1.5 + 1.2 * u), rise = m.a[2] * u, wild = 0.10 + 0.22 * u, lean_ = 0.55 * windNow * m.a[2] * u * u;
            for (int j = 0; j < 3; j++) { to[j] = f.at[j]; for (int a = 0; a < 3; a++) to[j] += (m.loc[a] + m.b[a]) * f.R[a * 3 + j]; X[j] = j == 0 ? w_ : 0; Y[j] = j == 1 ? tall : 0; Z[j] = j == 2 ? w_ : 0; }
            to[0] += cos(WindDir()) * lean_ + wild * 0.6 * sin(T * 9.1 + k_ * 2.1 + 4 * u); to[1] += rise + 0.02 * tall; to[2] += sin(WindDir()) * lean_ + wild * 0.6 * cos(T * 7.7 + k_ * 1.7 + 5 * u); Y[0] = tall * 0.35 * (cos(WindDir()) * windNow * u + 0.3 * sin(T * 11 + k_)); Y[2] = tall * 0.35 * (sin(WindDir()) * windNow * u + 0.3 * cos(T * 9 + k_)); return true;
        }
        if (m.anim == 25) { for (int j = 0; j < 3; j++) to[j] = m.a[j], X[j] = j == 0, Y[j] = j == 1, Z[j] = j == 2; return true; }      // put down somewhere else, upright
        if (m.anim == 24) {                                    // a strip of a flag: all of them end to end along one wave, downwind
            const int n = std::max(1, m.axis % 100), k_ = m.axis / 100; const double L = m.hx, w_ = m.a[0], wind = std::min(1.0, std::max(0.0, (double)windNow)), ph = f.at[0] * 0.37 + f.at[2] * 0.21, dir = WindDir() + 0.22 * sin(T * 0.19 + ph) + 0.08 * sin(T * 0.53 + ph), c_ = cos(dir), s_ = sin(dir), run = T * (4.2 + 1.8 / std::max(1.0, L));
            auto at_ = [&](int q, double* o) { const double u = (double)q / n, x = m.a[1] + 0.97 * L * u, side = L * (0.030 + 0.045 * wind) * pow(u, 0.75) * (sin(7.6 * u - run + ph) + 0.35 * sin(13.1 * u - 1.7 * run)); o[0] = x * c_ - side * s_; o[2] = x * s_ + side * c_; o[1] = -L * 0.11 * (1.15 - wind) * pow(u, 1.6); };
            double a_[3], b_[3]; at_(k_, a_); at_(k_ + 1, b_); for (int j = 0; j < 3; j++) { X[j] = 1.005 * (b_[j] - a_[j]) / w_; Y[j] = j == 1; to[j] = f.at[j] + (a_[j] + b_[j]) / 2; } to[1] += m.loc[1]; const double h = std::max(1e-6, hypot(X[0], X[2])); Z[0] = -X[2] / h; Z[1] = 0; Z[2] = X[0] / h; return true;
        }
        if (m.anim == 27) {                                    // falls from the end of a boom to the heap or into the truck, and is gone there
            const int n = std::max(1, m.axis % 100), k_ = m.axis / 100; auto d_ = dropTo.find(stand[m.f].name); const double drop = d_ == dropTo.end() ? m.a[2] : std::max(0.4, m.loc[1] + m.b[1] - d_->second), u = fmod(T / m.hx + (double)k_ / n + 0.03 * (k_ % 7), 1.0), sec_ = u * m.hx, y_ = 1.0 * sec_ + 4.9 * sec_ * sec_; if (y_ > drop) return false;
            const double R = m.a[0] / 0.03, w_ = 5 * sec_ + k_, c_ = cos(w_), s_ = sin(w_); for (int j = 0; j < 3; j++) { to[j] = f.at[j]; for (int a = 0; a < 3; a++) to[j] += (m.loc[a] + m.b[a] + (a == 0 ? m.a[1] * (0.35 + sec_) : a == 2 && stand[m.f].id[4] == 's' ? 1.1 * sec_ : 0)) * f.R[a * 3 + j]; }
            to[1] -= y_; X[0] = R * c_; X[1] = R * s_; X[2] = 0; Y[0] = -R * s_; Y[1] = R * c_; Y[2] = 0; Z[0] = Z[1] = 0; Z[2] = R; return true;
        }
        if (m.anim == 23) {                                    // a clod that hops: up and down on its spot, then still for a moment
            const double u = fmod(T / m.hx + 0.137 * (m.axis / 100) + f.at[0] * 0.13, 1.0) * 1.6, up_ = u < 1 ? 4 * u * (1 - u) * m.a[1] : 0, R = m.a[0] / 0.03, w_ = u < 1 ? 9 * u : 0, c_ = cos(w_), s_ = sin(w_); for (int j = 0; j < 3; j++) { to[j] = f.at[j]; for (int a = 0; a < 3; a++) to[j] += (m.loc[a] + m.b[a]) * f.R[a * 3 + j]; } to[1] += up_; X[0] = R * c_; X[1] = R * s_; X[2] = 0; Y[0] = -R * s_; Y[1] = R * c_; Y[2] = 0; Z[0] = Z[1] = 0; Z[2] = R; return true;
        }
        if (m.anim == 0) { stretch(m.a, m.b, m.hx, m.hy, m.ox); return true; }
        if (m.anim == 1) { lz[1] = up; lz[2] = sqrt(1 - up * up); ly[1] = lz[2]; ly[2] = -up; }
        else if (m.anim == 2) { lz[1] = cos(phi); lz[2] = sin(phi); ly[1] = lz[2]; ly[2] = -lz[1]; }
        else if (m.anim == 3) t[1] += 3.0 * up;
        else if (m.anim == 4) {                                // from the crank's pin to the beam's tail; drawn 2.35 m long, a little forward at rest
            const double c0 = cos(phi), s0 = sin(phi), P[3] = { m.loc[0], 1.9 + 0.7 * c0, -2.6 + 0.7 * s0 }, E[3] = { m.loc[0], 4.2 - 2.6 * up, 0.2 - 2.6 * sqrt(1 - up * up) };
            const double r0 = atan2(-0.5, 2.3), r1 = atan2(E[2] - P[2], E[1] - P[1]), q = r1 - r0;
            ly[1] = cos(q); ly[2] = sin(q); lz[1] = -sin(q); lz[2] = cos(q); t[1] = (P[1] + E[1]) / 2; t[2] = (P[2] + E[2]) / 2;
        } else if (m.anim == 5) t[1] += -2.6 + 2.6 * cos(T * 0.7);
        else if (m.anim == 6) t[1] += m.hx;
        else if (m.anim == 7) { const double g = 0.85 + 0.15 * sin(T * 17) * sin(T * 11.3), tall = 1.0 + 0.25 * sin(T * 13.1) * sin(T * 7.7); lx[0] = 0.17 / 0.03 * g; ly[1] = 0.42 / 0.03 * tall; lz[2] = 0.17 / 0.03 * g; t[1] += 0.42 * tall + 0.08; }
        else if (m.anim == 9 || m.anim == 11 || m.anim == 15) {      // a lit pane; one that blinks; a welder's arc
            double k_ = 1; if (m.anim == 11) { if (fmod(T * 0.9 + f.at[0] * 0.13 + m.loc[1] * 0.2, 1.0) > 0.45) return false; } if (m.anim == 15) { const double n_ = sin(T * 47) * sin(T * 31.7) * sin(T * 3.1); if (n_ < -0.05 || fmod(T, 7) > 5) return false; k_ = 0.6 + n_; }
            lx[0] = m.a[0] / 0.03 * k_; ly[1] = m.a[1] / 0.03 * k_; lz[2] = m.a[2] / 0.03 * k_; for (int j = 0; j < 3; j++) t[j] += m.b[j];
        } else if (m.anim == 28) {                             // corona: a short violet spark at an insulator, here and there, never two alike
            const double slot = floor(T * 9 + m.axis * 0.37 + f.at[0] * 0.11), r_ = fmod(fabs(sin(slot * 12.9898 + m.axis * 78.233 + f.at[2]) * 43758.5453), 1.0), q_ = fmod(r_ * 97.31, 1.0); if (r_ > 0.34) return false;
            const double g_ = (0.35 + 0.9 * q_) * (0.7 + 0.3 * sin(T * 71 + m.axis)) / 0.012, jx = 0.09 * (fmod(r_ * 313.7, 1.0) - 0.5), jz = 0.09 * (fmod(r_ * 571.3, 1.0) - 0.5); lx[0] = m.a[0] * g_; ly[1] = m.a[1] * g_ * (1 + q_); lz[2] = m.a[2] * g_; t[0] += m.b[0] + jx; t[1] += m.b[1] - 0.05 * q_; t[2] += m.b[2] + jz;
        } else if (m.anim == 22) { const double c_ = cos(m.ox), s_ = sin(m.ox); lx[0] = c_; lx[2] = -s_; lz[0] = s_; lz[2] = c_;
        } else if (m.anim == 19) {                             // a bar of light, turned in the plane of its board, flashing
            if (m.from > 0 && fmod(T * m.from, 1.0) > 0.5) return false; const double c_ = cos(m.ox), s_ = sin(m.ox); lx[0] = c_ * m.a[0] / 0.03; lx[1] = s_ * m.a[0] / 0.03; ly[0] = -s_ * m.a[1] / 0.03; ly[1] = c_ * m.a[1] / 0.03; lz[2] = m.a[2] / 0.03; for (int j = 0; j < 3; j++) t[j] += m.b[j];
        } else if (m.anim == 8 || (m.anim >= 12 && m.anim <= 14)) {
            double a_ = 0; const double ph = f.at[0] * 0.7 + f.at[2] * 0.3; if (m.anim == 8) a_ = fmod(T * m.hx, 2 * PI); else if (m.anim == 12) a_ = 0.5 * sin(T * 0.23) + m.hx * 0.4 * sin(T * 1.7 + ph) + m.hx * 0.2 * sin(T * 3.9 + ph); else if (m.anim == 14) a_ = m.hx * sin(T * 2.6 + ph);
            else { const double d_ = hypot(eye_[0] - f.at[0], eye_[2] - f.at[2]); a_ = m.hx * std::max(0.0, std::min(1.0, (12 - d_) / 4)); }
            const double c_ = cos(a_), s_ = sin(a_); if (m.axis == 0) ly[1] = c_, ly[2] = s_, lz[1] = -s_, lz[2] = c_; else if (m.axis == 1) lx[0] = c_, lx[2] = -s_, lz[0] = s_, lz[2] = c_; else lx[0] = c_, lx[1] = s_, ly[0] = -s_, ly[1] = c_;
        }
        for (int j = 0; j < 3; j++) { X[j] = lx[0] * f.R[j] + lx[1] * f.R[3 + j] + lx[2] * f.R[6 + j]; Y[j] = ly[0] * f.R[j] + ly[1] * f.R[3 + j] + ly[2] * f.R[6 + j]; Z[j] = lz[0] * f.R[j] + lz[1] * f.R[3 + j] + lz[2] * f.R[6 + j]; to[j] = f.at[j] + t[0] * f.R[j] + t[1] * f.R[3 + j] + t[2] * f.R[6 + j]; }
        return true;
    }
    return false;
}

// ---- oil
static const double WELL = 2, REFINE = 4, YIELD = 0.9, TANK = 100, CAN = 20, DRILL_S = 180, DRILL_COST = 5000, BURN_REACH = 35;   // m3 a minute; m3 of fuel out of one; m3
static const double OILPRICE[3] = { 0, 200, 400 }, OILMW[3] = { 0, 6, 8 };                      // crude, fuel: $ for a cubic metre at the well, MW minutes in it
static const char* const OILNAME[3] = { "", "crude oil", "fuel" };
struct Store { int what; double m3; };
static std::map<std::string, Store> stores; static std::map<std::string, double> drilled;      // tanks and tank containers; well pads, 0 to 1
static std::map<std::string, std::string> oilSays; static std::map<std::string, std::pair<double, double>> refinery;      // a line for the card of each; crude waiting in, fuel waiting out
static bool pressRoof(const std::string& n);
struct Press { double gravel, oil, coal; }; static std::map<std::string, Press> presses; static double coalMade; static const double PRESS_GRAVEL = 8, PRESS_OIL = 4, PRESS_S = 75;      // m3 of each in a full box, seconds to make one
static double oilCash, oilRate, oilSold, oilTrucked, fuelMade, oilFired, oilMW; static int pumping;
// how much oil lies under a place: the same for everybody, from 0.4 to 1.6
static double Rich(double x, double z) {
    auto h = [](long long a, long long b) { unsigned long long v = (unsigned long long)(a * 73856093ll ^ b * 19349663ll) * 0x9E3779B97F4A7C15ull; v ^= v >> 29; v *= 0xBF58476D1CE4E5B9ull; v ^= v >> 32; return (double)(v % 10000) / 9999.0; };
    x /= 120; z /= 120; const double fx = floor(x), fz = floor(z); double u = x - fx, v = z - fz; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); const long long a = (long long)fx, b = (long long)fz;
    const double k = (h(a, b) * (1 - u) + h(a + 1, b) * u) * (1 - v) + (h(a, b + 1) * (1 - u) + h(a + 1, b + 1) * u) * v; return 0.4 + 1.2 * k;
}
static const char* richName(double r) { return r < 0.7 ? "poor" : r < 1.0 ? "fair" : r < 1.25 ? "good" : "rich"; }
static bool holdsOil(const char* id) { return !strcmp(id, "stl_otank") || !strcmp(id, "stl_ocan"); }
static double far1(const double* at, int what) {               // what a depot pays more for: how far the oil came, 1 to 2
    double d = 1e9; for (auto& s : stand) if (!strcmp(s.id, what == 2 ? "stl_oref_f" : "stl_well_f")) d = std::min(d, flat(s.at, at)); return d > 1e8 ? 1 : 1 + std::min(1.0, d / 600); }
static bool OnNow(const std::string& name) { for (auto& q : nodes) if (q.user && q.on && q.name == name) return true; return false; }
static const Stand* onHost(const char* id, const std::string& host) { for (auto& s : stand) if (!strcmp(s.id, id) && s.host == host) return &s; return NULL; }
static void MeetOil(int n) {
    std::map<std::string, bool> here;
    for (int i = 0; i < n; i++) {
        const bool st = holdsOil(all[i].id), pad = !strcmp(all[i].id, "stl_well_f"), pr = !strcmp(all[i].id, "stl_press"); if (!st && !pad && !pr) continue; const std::string name = all[i].name; here[name] = true; int v = 0;
        if (st && !stores.count(name)) { Store s = { 0, 0 }; if (Recall("oil", name.c_str(), all[i].at, &v) && v > 0) s.what = std::min(2, v / 1000000), s.m3 = v % 1000000 / 1000.0; if (s.what < 1) s.m3 = 0; stores[name] = s; }
        if (pr && !presses.count(name)) { Press p = { 0, 0, 0 }; if (Recall("oil", name.c_str(), all[i].at, &v) && v > 0) p.coal = std::min(3.0, v / 100.0); presses[name] = p; }
        if (pad && !drilled.count(name)) drilled[name] = Recall("oil", name.c_str(), all[i].at, &v) ? std::min(100, std::max(0, v)) / 100.0 : 0;
    }
    for (auto it = stores.begin(); it != stores.end();) if (here.count(it->first)) ++it; else it = stores.erase(it);
    for (auto it = presses.begin(); it != presses.end();) if (here.count(it->first)) ++it; else it = presses.erase(it);
    for (auto it = drilled.begin(); it != drilled.end();) if (here.count(it->first)) ++it; else it = drilled.erase(it);
}
static void KeepOil(int n) {
    std::vector<Kept> a; for (int i = 0; i < n; i++) { auto s = stores.find(all[i].name); auto d = drilled.find(all[i].name); const int v = s != stores.end() ? (s->second.m3 > 0.0005 ? s->second.what * 1000000 + (int)lround(s->second.m3 * 1000) : 0) : d != drilled.end() ? (int)floor(d->second * 100 + 1e-6) : presses.count(all[i].name) ? (int)floor(presses[all[i].name].coal * 100) : -1; if (v >= 0) a.push_back({ all[i].name, all[i].at[0], all[i].at[2], v }); }
    if (!a.empty()) Keep("oil", a);
    static double l_[4] = { -1, -1, -1, -1 }; const double now[4] = { oilSold, oilTrucked, fuelMade, coalMade }; static const char* const S_[4] = { "oil_sold", "oil_trucked", "fuel_made", "coal_made" };
    if (officeKnown) for (int k = 0; k < 4; k++) if (l_[k] != floor(now[k])) { l_[k] = floor(now[k]); if (now[k] >= 1) Save(S_[k], NULL, officeAt, (Bits)now[k]); }
}
static void Oil(int n, double sec) {                           // once a second, on the host, after the power is shared
    oilSays.clear(); gaugeOf.clear(); flameOn.clear(); drilling.clear(); pumping = 0; const double before = oilCash, fired = oilFired;
    std::vector<int> net(ends_.size()); for (size_t k = 0; k < net.size(); k++) net[k] = (int)k;
    std::map<int, int> first;
    for (int k = 0; k < (int)ends_.size(); k++) { const char* id = stand[ends_[k].s].id; if (ENDDEF[ends_[k].d].what != 1) continue; if (ends_[k].to >= 0) net[find(net, k)] = find(net, ends_[k].to); if (strcmp(id, "stl_oref_f")) { if (first.count(ends_[k].s)) net[find(net, k)] = find(net, first[ends_[k].s]); else first[ends_[k].s] = k; } }
    struct Net { double from[3]; std::vector<int> wells, tanks, furnaces, outs, racks, depots, burners, mills; }; std::map<int, Net> N;
    for (int k = 0; k < (int)ends_.size(); k++) if (ENDDEF[ends_[k].d].what == 1) {
        const int s = ends_[k].s; const char* id = stand[s].id; if (first.count(s) && first[s] != k) continue; Net& q = N[find(net, k)];
        if (!strcmp(id, "stl_well_f")) q.wells.push_back(s); else if (!strcmp(id, "stl_otank")) q.tanks.push_back(s); else if (!strcmp(id, "stl_oref_f")) (ENDDEF[ends_[k].d].side < 0 ? q.furnaces : q.outs).push_back(s);
        else if (!strcmp(id, "stl_orack_f")) q.racks.push_back(s); else if (!strcmp(id, "stl_odep_f")) q.depots.push_back(s); else if (!strcmp(id, "stl_oburn_f")) q.burners.push_back(s); else if (!strcmp(id, "stl_press")) q.mills.push_back(s);
    }
    char b[96];
    // wells: drill, then pump
    std::map<int, double> flow; std::map<std::string, bool> ref;
    for (int k = 0; k < (int)stand.size(); k++) if (!strcmp(stand[k].id, "stl_well_f")) {
        const Stand& s = stand[k]; double& d = drilled[s.name]; const Stand* rig = onHost("stl_derrick", s.name); const Stand* jack = onHost("stl_pjack", s.name); const double r = Rich(s.at[0], s.at[2]); drilling["?" + s.name] = d >= 1;
        if (d < 1 && rig) { const double was_ = d; d = std::min(1.0, d + sec / DRILL_S); bill += (d - was_) * DRILL_COST; drilling[s.name] = true; if (d >= 1) { snprintf(b, sizeof b, "Oil! A %s well, %.1f m3 a minute", richName(r), WELL * r); ml->Toast(b); ml->Log(MOD, "%s: %s", s.name.c_str(), b); } }
        const bool on = jack && OnNow(jack->name);
        if (d < 1) snprintf(b, sizeof b, rig ? "Drilling: %.0f%%" : d > 0 ? "Drilled %.0f%%. Needs the derrick to go on" : "Not drilled. Crane a derrick onto it", d * 100);
        else if (!jack) snprintf(b, sizeof b, rig ? "Drilled. Crane the derrick away, set a pumpjack" : "Drilled. Crane a pumpjack onto it");
        else if (!on) snprintf(b, sizeof b, "The pumpjack needs power: a wooden line pole within 40 m"); else { flow[k] = WELL * r * sec / 60; pumping++; snprintf(b, sizeof b, "Pumping %.1f m3 a minute", WELL * r); }
        oilSays[s.name] = b;
    }
    for (auto& s : stand) if (!strcmp(s.id, "stl_oref_f")) { const Stand* h = onHost("stl_oheat", s.name); const Stand* c = onHost("stl_ocol", s.name); auto& q = refinery[s.name]; const bool on = h && c && OnNow(h->name); ref[s.name] = on;
        if (on) { const double d = std::min(q.first, std::max(0.0, std::min(REFINE * sec / 60, (4 - q.second) / YIELD))); q.first -= d; q.second += d * YIELD; fuelMade += d * YIELD; if (d > 0) flameOn[s.name] = true; snprintf(b, sizeof b, d > 0 ? "Making %.1f m3 of fuel a minute" : q.second > 3.9 ? "Full: its fuel has nowhere to go" : "Waiting for crude oil", d * YIELD * 60 / sec); }
        else snprintf(b, sizeof b, !h ? "Needs its furnace" : !c ? "Needs its column" : "The furnace needs power: a wooden line pole within 40 m"); oilSays[s.name] = b; }
    for (auto& s : stand) if (!strcmp(s.id, "stl_press")) {
        Press& p = presses[s.name]; const bool on = OnNow(s.name); double d = on ? std::min(sec * (pressRoof(s.name) ? 1.25 : 1) / PRESS_S, std::max(0.0, 3 - p.coal)) : 0; d = std::max(0.0, std::min(d, std::min(p.gravel / PRESS_GRAVEL, p.oil / PRESS_OIL)));
        p.gravel -= d * PRESS_GRAVEL; p.oil -= d * PRESS_OIL; p.coal += d; coalMade += d; if (d > 0) Works(s.name); bool silo = false; for (auto& l : stand) silo |= !strcmp(l.id, "stl_load") && flat(l.at, s.at) < PRESS_REACH;
        snprintf(b, sizeof b, !on ? noPower(s.name).c_str() : p.coal > 2.99 ? "Full: 3 boxes of coal wait for a loader" : d > 0 ? "Pressing. %.1f boxes of coal ready" : p.gravel < 0.05 && p.oil < 0.05 ? "Needs gravel by conveyor and oil by pipe" : p.gravel < p.oil * 2 ? "Needs gravel: bring it by conveyor" : "Needs oil: bolt a pipe to it", p.coal); oilSays[s.name] = silo || !on ? b : "No coal loader within 30 m";
    }
    // tank containers: where each stands, seen from a rack or a bay
    std::vector<int> cans; for (int i = 0; i < n; i++) if (!all[i].moving && !strcmp(all[i].id, "stl_ocan")) cans.push_back(i);
    auto canAt = [&](const Stand& s, double x) { for (int i : cans) { double l[3]; Local(s.at, s.yaw, all[i].at, l); if (fabs(l[0] - x) < 1.5 && fabs(l[2]) < 2.2 && l[1] > -0.8 && l[1] < 3) return i; } return -1; };
    auto stationNear = [&](const Stand& s) { int best = -1; double d = BURN_REACH; for (size_t k = 0; k < stations.size(); k++) if (flat(stations[k].at, s.at) < d) d = flat(stations[k].at, s.at), best = (int)k; return best; };
    auto burnerWants = [&](const Stand& s, int what) { const Stand* m = onHost("stl_oburn", s.name); const int st = stationNear(s); if (!m || !OnNow(m->name) || st < 0 || !stations[st].missing.empty()) return 0.0; const Heat& h = heats[stations[st].name]; return h.stop ? 0.0 : std::max(0.0, 40 - h.hopper) / OILMW[what]; };
    auto burn_ = [&](const Stand& s, int what, double m3) { const Stand* bm = onHost("stl_oburn", s.name); if (bm) Works(bm->name); const int st = stationNear(s); heats[stations[st].name].hopper += m3 * OILMW[what]; };
    auto sell = [&](const Stand& s, int what, double m3) { oilCash += m3 * OILPRICE[what] * far1(s.at, what); oilSold += m3; };
    for (auto& s : stand) if (!strcmp(s.id, "stl_odep_f") || !strcmp(s.id, "stl_oburn_f")) {      // from a container first: a truck waits
        const bool dep = s.id[5] == 'd'; const Stand* m = onHost(dep ? "stl_odep" : "stl_oburn", s.name); const bool on = m && OnNow(m->name); const int c = canAt(s, 2.6);
        if (!m) { oilSays[s.name] = dep ? "Needs its office building" : "Needs its burner"; continue; }
        if (!on) { oilSays[s.name] = noPower(s.name); continue; }
        if (!dep && stationNear(s) < 0) { oilSays[s.name] = "No power station within 35 m"; continue; }
        if (dep) snprintf(b, sizeof b, "Pays $%.0f for crude, $%.0f for fuel, each m3", OILPRICE[1] * far1(s.at, 1), OILPRICE[2] * far1(s.at, 2)); else snprintf(b, sizeof b, "Ready. Waiting for oil");
        if (c >= 0) { Store& q = stores[all[c].name]; if (q.m3 > 0.0005 && q.what) { double d = std::min(q.m3, 30 * sec / 60); if (!dep) d = std::min(d, burnerWants(s, q.what)); if (d > 0) { if (dep) { sell(s, q.what, d); oilTrucked += d; snprintf(b, sizeof b, "Unloading %s: $%.0f a m3", OILNAME[q.what], OILPRICE[q.what] * far1(s.at, q.what)); } else { burn_(s, q.what, d); oilFired += d * OILMW[q.what]; snprintf(b, sizeof b, "Burning %s from the container", OILNAME[q.what]); } q.m3 -= d; if (q.m3 < 0.0005) q.m3 = 0, q.what = 0; } } }
        oilSays[s.name] = b;
    }
    for (auto& e : N) {
        Net& q = e.second; int what = !q.wells.empty() || !q.furnaces.empty() ? 1 : !q.outs.empty() ? 2 : 0; const bool mixed = (!q.wells.empty() || !q.furnaces.empty()) && !q.outs.empty();
        if (mixed) { say("Pipeline: crude oil and fuel in one line. Crude goes in at the brown end of a refinery, fuel out at the green"); continue; }
        if (!what) for (int t : q.tanks) { const Store& s = stores[stand[t].name]; if (s.m3 > 0.001) { what = s.what; break; } }
        std::vector<Store*> T; for (int t : q.tanks) { Store& s = stores[stand[t].name]; if (s.m3 > 0.001 && s.what != what) { say(std::string("Oil tank: it still holds ") + OILNAME[s.what] + ". Empty it before it takes " + (what ? OILNAME[what] : "more")); continue; } T.push_back(&s); }
        if (!what) { continue; }
        double fresh = 0, start; for (int w : q.wells) fresh += flow.count(w) ? flow[w] : 0; for (int o : q.outs) fresh += refinery[stand[o].name].second; start = fresh;
        auto stock = [&](double keep) { double v = fresh; for (auto t : T) v += std::max(0.0, t->m3 - keep); return v; };
        auto take = [&](double want, double keep) { double got = std::min(want, fresh); fresh -= got; for (auto t : T) { const double d = std::min(want - got, std::max(0.0, t->m3 - keep)); t->m3 -= d; got += d; } return got; };
        for (int k : q.burners) { const double d = take(std::min(burnerWants(stand[k], what), 30 * sec / 60), 0); if (d > 0) { burn_(stand[k], what, d); oilFired += d * OILMW[what]; snprintf(b, sizeof b, "Burning %s from the pipeline", OILNAME[what]); oilSays[stand[k].name] = b; } }
        for (int k : q.burners) { const int st = stationNear(stand[k]); if (st >= 0) stations[st].pile += stock(0) * OILMW[what]; }
        for (int k : q.mills) { Press& p = presses[stand[k].name]; p.oil += take(std::min(8 - p.oil, 10 * sec / 60), 0); }
        for (int k : q.furnaces) { auto& r = refinery[stand[k].name]; if (ref[stand[k].name]) r.first += take(std::max(0.0, 2 * REFINE * sec / 60 - r.first), 0); }
        for (int k : q.racks) { const Stand& s = stand[k]; const Stand* m = onHost("stl_orack", s.name); if (!m || !OnNow(m->name)) { oilSays[s.name] = m ? noPower(m->name) : std::string("Needs its loading arm"); continue; }
            const int c = canAt(s, 2.6); if (c < 0) { snprintf(b, sizeof b, "%.0f m3 of %s ready. Stop a tank container under the arm", stock(0), OILNAME[what]); oilSays[s.name] = b; continue; }
            Store& v = stores[all[c].name]; if (v.m3 > 0.001 && v.what != what) { snprintf(b, sizeof b, "The container holds %s, this line %s", OILNAME[v.what], OILNAME[what]); oilSays[s.name] = b; continue; }
            const double d = take(std::min(CAN - v.m3, 30 * sec / 60), 0); if (d > 0) v.what = what, v.m3 += d; snprintf(b, sizeof b, CAN - v.m3 < 0.01 ? "Full: 20 m3 of %s. Drive it to a fuel depot" : "Filling with %s", OILNAME[what]); oilSays[s.name] = b; }
        for (int k : q.depots) { const Stand& s = stand[k]; const Stand* m = onHost("stl_odep", s.name); if (!m || !OnNow(m->name)) continue; const double d = take(10 * sec / 60, TANK / 2); if (d > 0) { sell(s, what, d); snprintf(b, sizeof b, "Selling %.1f m3 of %s a minute, $%.0f each", d * 60 / sec, OILNAME[what], OILPRICE[what] * far1(s.at, what)); oilSays[s.name] = b; } }
        for (auto t : T) { const double d = std::min(fresh, TANK - t->m3); if (d > 0) t->what = what, t->m3 += d, fresh -= d; if (t->m3 < 0.0005) t->m3 = 0, t->what = 0; }
        if (!q.outs.empty()) { double back = fresh; for (int o : q.outs) { auto& r = refinery[stand[o].name]; r.second = std::min(4.0, back); back -= r.second; } }
        else if (fresh > 1e-6 && start > 0 && fresh > start * 0.05) { say("Oil well: nowhere to put the oil. Pipe it to a tank, a refinery, a depot or a burner"); }
    }
    for (auto& s : stores) gaugeOf[s.first] = s.second.m3 / TANK;
    for (auto it = refinery.begin(); it != refinery.end();) if (ref.count(it->first)) ++it; else it = refinery.erase(it);
    for (auto& s : stand) if (!strcmp(s.id, "stl_orack_f") && !oilSays.count(s.name)) oilSays[s.name] = "Nothing in its pipe yet";
    oilMW += ((oilFired - fired) * 60 / std::max(0.1, sec) - oilMW) * std::min(1.0, sec / 20);
    oilRate += ((oilCash - before) * 60 / std::max(0.1, sec) - oilRate) * std::min(1.0, sec / 20);
}
static void OilKnown(double x, double z, char* out, size_t n);
static bool OilCard(const double* me, bool host, const char** title, char* state, size_t sn, char* hint, size_t hn) {
    const Stand* best = NULL; double d = 1e9; static const struct { const char* id; const char* t; double r; } WHO[] = { { "stl_well_f", "Oil well", 7 }, { "stl_otank", "Oil tank", 6 }, { "stl_oref_f", "Refinery", 8 }, { "stl_orack_f", "Loading rack", 5 }, { "stl_odep_f", "Fuel depot", 7 }, { "stl_oburn_f", "Oil burner", 7 }, { "stl_press", "Coal press", 6.5 }, { "stl_load", "Coal loader", 4.5 } };
    for (auto& s : stand) for (auto& w : WHO) if (!strcmp(w.id, s.id)) { const double x = flat(me, s.at); if (x < w.r && x < d && fabs(me[1] - s.at[1]) < 8) d = x, best = &s, *title = w.t; }
    // a tank container: as close as you are to it
    for (const Box& b : boxes_) if (b.can && flat(me, b.at) < std::min(3.6, d) && fabs(me[1] - b.at[1]) < 4) {
        *title = "Tank container"; if (!host) snprintf(state, sn, "The host's game keeps count of the oil"); else { auto s = stores.find(b.name); if (s == stores.end() || s->second.m3 < 0.005) snprintf(state, sn, "Empty"), snprintf(hint, hn, "Stop it under a loading rack"); else snprintf(state, sn, "%.1f of %.0f m3 of %s", s->second.m3, CAN, OILNAME[s->second.what]), snprintf(hint, hn, "Take it to a fuel depot, or an oil burner"); }
        if (best && !strcmp(best->id, "stl_orack_f") && oilSays.count(best->name)) snprintf(hint, hn, "%s", oilSays[best->name].c_str());
        return true;
    }
    if (best) {
        if (!host) { snprintf(state, sn, "The host's game runs the oil"); return true; }
        if (!strcmp(best->id, "stl_otank")) { const Store& s = stores[best->name]; if (s.m3 < 0.005) snprintf(state, sn, "Empty"); else snprintf(state, sn, "%.0f of %.0f m3 of %s", s.m3, TANK, OILNAME[s.what]); snprintf(hint, hn, "Pipes join at the ball ends, within 5 m"); return true; }
        if (!strcmp(best->id, "stl_load")) { double c = 0; bool any = false; for (auto& s : stand) if (!strcmp(s.id, "stl_press") && flat(s.at, best->at) < PRESS_REACH) any = true, c += presses[s.name].coal; const bool on = OnNow(best->name);
            if (!on) snprintf(state, sn, "%s", noPower(best->name).c_str()); else if (any) snprintf(state, sn, "%.1f boxes of coal in the presses", c); else snprintf(state, sn, buyCoal ? "Buys coal: $%.0f a box" : "No coal", COAL_PRICE);
            snprintf(hint, hn, "%s", any || buyCoal ? "Set a coal box under it" : "Build a coal press within 30 m: gravel and oil make coal"); return true; }
        if (!strcmp(best->id, "stl_press")) { const Press& p = presses[best->name]; snprintf(hint, hn, pressRoof(best->name) ? "%.0f m3 of gravel, %.1f m3 of oil. A box takes 8 and 4. Roof +25%%" : "%.0f m3 of gravel, %.1f m3 of oil. A box takes 8 and 4. A roof: 25%% faster", p.gravel, p.oil); }
        snprintf(state, sn, "%s", oilSays.count(best->name) ? oilSays[best->name].c_str() : "Bolt it up");
        if (!strcmp(best->id, "stl_well_f")) { auto q = drilled.find(best->name); const double r = Rich(best->at[0], best->at[2]); if (q != drilled.end() && q->second >= 1) snprintf(hint, hn, "Oil here: %s, %.1f m3 a minute", richName(r), WELL * r); else OilKnown(best->at[0], best->at[2], hint, hn); }
        if (!strcmp(best->id, "stl_odep_f")) snprintf(hint, hn, "$%.0f a minute lately. Further from the source pays more", oilRate);
        return true;
    }
    for (auto& e : ends_) if (flat(me, e.w) < 2.2 && fabs(me[1] - e.w[1]) < 3 && ENDDEF[e.d].parts && e.cand < 0 && !(ENDDEF[e.d].what && e.to >= 0)) {
        *title = ENDDEF[e.d].what ? "Pipe end" : "Conveyor end"; snprintf(state, sn, e.to >= 0 ? "Linked" : "Open"); if (e.to < 0) snprintf(hint, hn, "Set the next end within 5 m of it, pointing its way"); return true; }
    return false;
}
static double OilCount(const char* w) { return !strcmp(w, "#wells") ? pumping : !strcmp(w, "#trucked") ? floor(oilTrucked) : !strcmp(w, "#fuel") ? floor(fuelMade) : !strcmp(w, "#oilsold") ? floor(oilSold) : !strcmp(w, "#oilmw") ? oilMW : !strcmp(w, "#tpress") ? floor(coalMade) : 0; }
// what a player may do is the kit's to say: 0 nothing, 1 bolt, 2 bolt and unbolt
static void* kit_(const char* f) { HMODULE m = GetModuleHandleW(L"stl_steel_code.dll"); if (!m) m = GetModuleHandleW(L"stl_steel_code.1.dll"); return m ? (void*)GetProcAddress(m, f) : NULL; }
static int mayOf(Id id) { static int (*f)(unsigned long long); if (!f) f = (int (*)(unsigned long long))kit_("STL_MayV1"); return f ? f(id) : 0; }
static int mine() { if (isHost) return 2; static int (*f)(void); if (!f) f = (int (*)(void))kit_("STL_MineV1"); const int v = f ? f() : 0; return v < 0 ? 0 : v; }
// the joint you look at: within half a metre of the look, 5 m from you at most. -2: the kit does not know where you look
static int seenJoint(const double* at) {
    static int (*f)(double*, double*); if (!f) f = (int (*)(double*, double*))kit_("STL_LookV1"); double e[3], d[3]; if (!f || !f(e, d)) return -2; int best = -1; double c = 0.5;
    for (int k = 0; k < (int)jointPts.size(); k++) { const JointPt& q = jointPts[k]; if (flat(q.at, at) > 5 || fabs(q.at[1] - at[1]) > 6) continue; const double r[3] = { q.at[0] - e[0], q.at[1] - e[1], q.at[2] - e[2] }, t = r[0] * d[0] + r[1] * d[1] + r[2] * d[2]; if (t < 0) continue;
        const double m = sqrt(std::max(0.0, r[0] * r[0] + r[1] * r[1] + r[2] * r[2] - t * t)); if (m < c) c = m, best = k; }
    return best;
}
extern "C" __declspec(dllexport) int STLG_JointSeenV1(const double* at) { return (isHost || shared) && seenJoint(at) >= 0; }
// the card of a pipe joint you look at (or stand at), and its key
static bool JointCard(const double* me, bool press) {
    int k = seenJoint(me); if (k == -2) k = nearJoint(me, 2.2, false); if (k < 0) return false; MLCard c; memset(&c, 0, sizeof c); static char key[24]; key[0] = 0; ml->KeyName(MOD, "bolt", key, sizeof key); const bool on = jointPts[k].on, know = isHost || shared, may = mine() >= (on ? 2 : 1);
    c.title = "Pipe joint"; c.state = know ? on ? "Bolted" : "Lined up" : "The host's game knows if it is bolted"; if (know && may) { c.keys = 1; c.key[0] = key; c.what[0] = on ? "Unbolt it" : "Bolt it"; } else c.hint = !know ? "Put the Bolting wrench down here to bolt it" : on ? "The host has not let you unbolt" : "The host has not let you bolt";
    ml->Card(&c); if (!press || !know || !may) return true;
    if (isHost) Toggle(k); else { static DWORD asked; const DWORD t = GetTickCount(); if (t - asked > 300) { asked = t; if (!link_.Ask("J " + jointPts[k].a + " " + jointPts[k].b + (on ? " 0" : " 1"))) ml->Toast("The host's game does not answer"); } } return true;
}
// a guest's wrench, put down at a joint
static void JointWrench(uintptr_t site, int n, DWORD now) {
    struct W { double at[3]; DWORD still; bool used; }; static std::map<std::string, W> seen;
    for (int i = 0; i < n; i++) if (!strcmp(all[i].id, "stl_wrench")) {
        auto it = seen.find(all[i].name); if (it == seen.end()) { W w; memcpy(w.at, all[i].at, sizeof w.at); w.still = now; w.used = true; seen[all[i].name] = w; continue; } W& w = it->second;
        if (all[i].moving || SB_Lent(site, all[i].machine) || flat(w.at, all[i].at) + fabs(w.at[1] - all[i].at[1]) > 0.15) { memcpy(w.at, all[i].at, sizeof w.at); w.still = now; w.used = false; continue; }
        if (w.used || now - w.still < 1000) continue; w.used = true; const int k = nearJoint(w.at, 3, true); if (k >= 0) { ml->Log(MOD, "wrench: pipe joint %s", jointPts[k].a.c_str()); Toggle(k); }
    }
}
static double GravelRoom(const std::string& n) { auto p = presses.find(n); return p == presses.end() ? 0 : std::max(0.0, 30 - p->second.gravel); }
static void GiveGravel(const std::string& n, double m3) { auto p = presses.find(n); if (p != presses.end()) p->second.gravel += m3; }
static double FromPresses(const double* at, double want) { double got = 0; for (auto& s : stand) if (!strcmp(s.id, "stl_press") && flat(s.at, at) < PRESS_REACH) { auto p = presses.find(s.name); if (p == presses.end()) continue; const double d = std::min(want - got, p->second.coal); p->second.coal -= d; got += d; } return got; }
#include "survey.h"
#include "boards.h"
#include "load.h"
#include "plan.h"
static std::string StageBring(const std::string& name, uintptr_t site, DWORD now); static uintptr_t laySite_();      // stage.h
// ---- between players: the host's table, and what guests ask for
static void CueTable(Table& T); static void CueTake(const Table& T); static void ShareTable(Table& T); static void ShareTake(const Table& T);      // hear.h
static void HostTable(Table& T, Bits done) {
    char b[160]; auto put_ = [&](const char* k, const std::string& n, const char* v) { T[k + n] = v; };
    for (auto& j : jointOf) if (j.first < j.second) put_("J", j.first, j.second.c_str());
    for (auto& c : coal) { snprintf(b, sizeof b, "%.3f", c.second); put_("C", c.first, b); }
    for (auto& q : stores) { snprintf(b, sizeof b, "%d %.1f", q.second.what, q.second.m3); put_("S", q.first, b); }
    for (auto& q : presses) { snprintf(b, sizeof b, "%.0f %.1f %.2f", q.second.gravel, q.second.oil, q.second.coal); put_("P", q.first, b); }
    for (auto& q : oilSays) put_("O", q.first, q.second.c_str());
    for (auto& q : drilling) put_("R", q.first, q.second ? "1" : "0"); for (auto& q : flameOn) put_("F", q.first, "1");
    for (auto& q : heats) { snprintf(b, sizeof b, "%.2f %d %.0f", q.second.heat, q.second.stop, q.second.hopper); put_("H", q.first, b); }
    for (auto& c : carrying) if (c.second.second > 0) put_("L", c.first, c.second.first < 0 ? "-1" : "1");
    for (auto& c : sortMode) { snprintf(b, sizeof b, "%d", c.second); put_("Q", c.first, b); } for (auto& c : shaftRate) { snprintf(b, sizeof b, "%.1f", c.second); put_("U", c.first, b); }
    for (auto& c : silos) { snprintf(b, sizeof b, "%.0f %.0f %.0f %s", siloM3(c.first), c.second.rate, c.second.money, c.second.last.empty() ? "-" : c.second.last.c_str()); put_("V", c.first, b); }
    for (auto& c : ready) if (c.second > 0) { snprintf(b, sizeof b, "%d", c.second); put_("Y", c.first, b); }
    for (auto& c : plants) { snprintf(b, sizeof b, "%.1f %d %.90s", c.second.stock, c.second.what, c.second.note.empty() ? "-" : c.second.note.c_str()); put_("X", c.first, b); }
    for (auto& f : flags) { snprintf(b, sizeof b, "%d %d", f.x, f.z); put_("G", b, "1"); }
    for (auto& c : scales) { const Scale& q = c.second; snprintf(b, sizeof b, "%d %.2f %.2f %.0f %.0f %.40s", q.state, q.m3, q.t, loadsWeighed, tonnesWeighed, q.what.empty() ? "-" : q.what.c_str()); put_("W", c.first, b); }
    for (auto& c : dev) if (devKind.count(c.first) && c.second != usualOf(devKind[c.first])) put_("E", c.first, c.second.c_str());
    for (auto& c : bins) { const Bin& q = c.second; snprintf(b, sizeof b, "%.1f %.1f %d %.40s~%.95s", allOf(q), q.t, q.st, q.what.empty() ? "-" : q.what.c_str(), q.say.c_str()); put_("A", c.first, b); }
    for (auto& c : bulks) { snprintf(b, sizeof b, "%.1f %.40s", c.second.m3, c.second.what.empty() ? "-" : c.second.what.c_str()); put_("K", c.first, b); }
    for (auto& c : signs) { snprintf(b, sizeof b, "%d~%s~%s~%s", c.second.arrow, c.second.line[0].c_str(), c.second.line[1].c_str(), c.second.line[2].c_str()); put_("N", c.first, b); }
    for (auto& c : busy_) put_("I", c.first, "1"); CueTable(T); ShareTable(T);
    for (auto& c : wheelDepth) { snprintf(b, sizeof b, "%.2f", c.second); put_("D", c.first, b); }
    if (anyWater) T["M"] = "1"; for (auto& c : intakes) { const Intake& q = c.second; snprintf(b, sizeof b, "%d %.2f %.2f", q.known ? 1 : 0, q.depth, q.level); std::string v = b; if ((int)q.ground.size() == PIPE + 1) for (double g : q.ground) { snprintf(b, sizeof b, " %.1f", g < -9e5 ? -1e6 : g); v += b; } put_("Z", c.first, v.c_str()); }
    snprintf(b, sizeof b, "%llu %d %.0f %.0f %.0f %.0f", done, lightsOff, oilRate, floor(logsDone), floor(gravelDone), floor(minedDone)); T["B"] = b;
}
static void TakeTable(const Table& T, Bits* done) {            // a guest's: everything from the host, nothing worked out here
    jointOf.clear(); stores.clear(); presses.clear(); oilSays.clear(); drilling.clear(); flameOn.clear(); gaugeOf.clear(); carrying.clear(); sortMode.clear(); shaftRate.clear(); anyWater = T.count("M") > 0; for (auto it = intakes.begin(); it != intakes.end();) if (T.count("Z" + it->first)) ++it; else it = intakes.erase(it); silos.clear(); plants.clear(); ready.clear(); wheelDepth.clear(); dev.clear(); signs.clear(); busy_.clear(); bins.clear(); bulks.clear(); std::map<std::string, Scale> sc_; std::vector<Flag> F;
    for (auto& e : T) {
        const std::string n = e.first.substr(1); const char* v = e.second.c_str(); double x, y, z; int k;
        switch (e.first[0]) {
        case 'J': jointOf[n] = v; jointOf[v] = n; break;
        case 'C': coal[n] = std::max(0.0, std::min(1.0, atof(v))); break;
        case 'S': if (sscanf(v, "%d %lf", &k, &x) == 2 && k >= 0 && k <= 2) { stores[n] = Store{ k, x }; gaugeOf[n] = std::min(1.0, x / TANK); } break;
        case 'P': if (sscanf(v, "%lf %lf %lf", &x, &y, &z) == 3) presses[n] = Press{ x, y, z }; break;
        case 'O': oilSays[n] = e.second.substr(0, 95); break;
        case 'R': drilling[n] = *v == '1'; break;
        case 'F': flameOn[n] = true; break;
        case 'Y': ready[n] = atoi(v); break;
        case 'I': busy_[n] = true; break;
        case 'E': dev[n] = v; break;
        case 'N': { const auto f = Fields(v, 4); Sign g; g.arrow = atoi(f[0].c_str()); for (int j = 0; j < 3; j++) g.line[j] = f[1 + j]; signs[n] = g; } break;
        case 'A': { int at_ = 0; Bin q; q.had = 0; if (sscanf(v, "%lf %lf %d %n", &q.m3, &q.t, &q.st, &at_) >= 3 && at_ > 0) { const auto f = Fields(v + at_, 2); q.what = f[0] == "-" ? "" : f[0]; q.say = f[1]; bins[n] = q; } } break;
        case 'K': { int at_ = 0; Bulk_ q; q.still = 0; q.under = false; q.at[0] = q.at[1] = q.at[2] = 1e9; if (sscanf(v, "%lf %n", &q.m3, &at_) >= 1 && at_ > 0) { q.what = v + at_; if (q.what == "-") q.what.clear(); bulks[n] = q; } } break;
        case 'D': wheelDepth[n] = atof(v); break;
        case 'Z': { Intake& q = intakes[n]; char* p; q.known = strtol(v, &p, 10) != 0; q.depth = strtod(p, &p); q.level = strtod(p, &p); std::vector<double> g; for (;;) { char* e; const double d = strtod(p, &e); if (e == p || g.size() > (size_t)PIPE) break; g.push_back(d); p = e; } if (g.size() == (size_t)PIPE + 1) q.ground.swap(g); else q.ground.clear(); } break;
        case 'W': { int at_ = 0; Scale q = {}; if (sscanf(v, "%d %lf %lf %lf %lf %n", &q.state, &q.m3, &q.t, &x, &y, &at_) >= 5 && at_ > 0) { q.what = v + at_; if (q.what == "-") q.what.clear(); loadsWeighed = x; tonnesWeighed = y; sc_[n] = q; } } break;
        case 'X': { int at_ = 0; Plant p; p.prog = 0; if (sscanf(v, "%lf %d %n", &p.stock, &p.what, &at_) >= 2 && at_ > 0) { p.note = v + at_; plants[n] = p; } } break;
        case 'G': { Flag f; if (sscanf(n.c_str(), "%d %d", &f.x, &f.z) == 2) F.push_back(f); } break;
        case 'Q': sortMode[n] = std::max(0, std::min(2, atoi(v))); break;
        case 'U': shaftRate[n] = atof(v); break;
        case 'V': { char m[40]; if (sscanf(v, "%lf %lf %lf %39s", &x, &y, &z, m) == 4) { Silo q; q.in[m] = x; q.rate = y; q.money = z; q.last = m; silos[n] = q; } } break;
        case 'L': carrying[n] = std::make_pair(*v == '-' ? -1 : 1, 9.0); break;
        case 'H': if (sscanf(v, "%lf %d %lf", &x, &k, &y) == 3) { Heat h = { x, k != 0, y }; heats[n] = h; } break;
        case 'B': { int off; double u = 0; if (sscanf(v, "%llu %d %lf %lf %lf %lf", done, &off, &x, &y, &z, &u) >= 5) lightsOff = off != 0, oilRate = x, logsDone = y, gravelDone = z, minedDone = u; } break;
        }
    }
    CueTake(T); ShareTake(T);
    AcquireSRWLockExclusive(&scaleLock); scales.swap(sc_); ReleaseSRWLockExclusive(&scaleLock);
    AcquireSRWLockExclusive(&flagLock); flags.swap(F); ReleaseSRWLockExclusive(&flagLock);
}
static void HearGuests() {
    for (auto& a : link_.asks) {
        char x[96], y[96]; int on; if (a.second.compare(0, 2, "Y ") == 0) { if (mayOf(a.first.id) < 1) { link_.Tell(a.first.id, "The host has not let you change that"); continue; } link_.Tell(a.first.id, StageBring(a.second.substr(2), laySite_(), GetTickCount())); continue; } if (a.second.compare(0, 2, "K ") == 0) { const std::string n_ = a.second.substr(2); if (mayOf(a.first.id) < 1) { link_.Tell(a.first.id, "The host has not let you change that"); continue; } if (plants.count(n_)) ChangePlant(n_); else for (auto& s : stand) if (s.name == n_ && !strcmp(s.id, "stl_sort")) { sortMode[n_] = ((sortMode.count(n_) ? sortMode[n_] : 0) + 1) % 3; KeepSorters(); } continue; }
        if (a.second.compare(0, 2, "E ") == 0) { const size_t e = a.second.find(' ', 2); if (mayOf(a.first.id) < 1) link_.Tell(a.first.id, "The host has not let you set that"); else if (e != std::string::npos && EditDev(a.second.substr(2, e - 2), a.second.substr(e + 1))) ml->Log(MOD, "player %d: set %s", a.first.no, a.second.substr(2, 60).c_str()); continue; }
        if (HearShot(a.second)) { ml->Log(MOD, "player %d: survey", a.first.no); continue; }
        if (sscanf(a.second.c_str(), "J %95s %95s %d", x, y, &on) != 3) continue; const int may = mayOf(a.first.id); std::string told = "That joint is not lined up any more";
        if (may < (on ? 1 : 2)) told = may ? "The host lets you bolt, not unbolt" : "The host has not given you a wrench yet";
        else for (int k = 0; k < (int)jointPts.size(); k++) if (jointPts[k].a == x && jointPts[k].b == y) { if (jointPts[k].on != (on != 0)) { quiet = true; Toggle(k); quiet = false; } told = on ? "Pipe joint bolted" : "Pipe joint opened"; break; }
        link_.Tell(a.first.id, told); ml->Log(MOD, "player %d: pipe joint %s, %s", a.first.no, x, told.c_str());
    }
    link_.asks.clear();
}
