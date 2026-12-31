// Cutting a piece into smaller ones. The new pieces are items of their own (cuts_t.h, written by s/cuts.py): the game is asked for them, out of sight above the site, then the old
// piece is taken away and they get its place, its turn and its speed. All of it on the host's game; everybody else sees it through the game itself
#include "cuts_t.h"
static const CutDef* cutOf(const char* id) { if (strncmp(id, "stl_cut_", 8)) return NULL; for (auto& c : CUTS) if (!strcmp(c.id, id)) return &c; return NULL; }
static const char* cutId(char kind, int len) { static char b[24]; if (kind == 'w' || kind == 'r' || kind == 'd') len = len >= 4 ? 4 : len >= 2 ? 2 : 1; snprintf(b, sizeof b, "stl_cut_%c%d", kind, len); return b; }
// ---- the body of a piece however it lies: its middle is where the piece's own turn puts it
static bool lies(const BodyRef& r, const SBPlaced& p, const TagDef* t) {
    if (fabs(r.m.perKg * t->kg * heftOf(p.name) - 1) > 1e-3) return false; const rg::V m = rg::turn({ r.q[0], r.q[1], r.q[2], r.q[3] }, { t->mid[0], t->mid[1], t->mid[2] }); double d = 0; for (int k = 0; k < 3; k++) d += fabs(r.pos[k] - m[k] - p.at[k]); return d < 0.45;
}
static bool bodyAny(const SBPlaced& p, BodyRef* out) {
    const TagDef* t = tagOf(p.id); if (!t || !listNow()) return false; static std::unordered_map<std::string, uintptr_t> last; static std::unordered_map<std::string, DWORD> missed; BodyRef r; auto l = last.find(p.name);
    if (l != last.end() && readBody(l->second, finder.posBytes, finder.motionAt, &r) && readMotion(&r) && lies(r, p, t)) { *out = r; return true; }
    const DWORD now = GetTickCount(); auto m = missed.find(p.name); if (m != missed.end() && now - m->second < 60) return false;
    static std::vector<uintptr_t> P; static DWORD at; if (now != at || (int)P.size() != finder.n) { at = now; P.resize(finder.n); if (!rd(finder.list, P.data(), P.size() * 8)) { P.clear(); return false; } }
    for (uintptr_t q : P) { if (!q || (q & 1) || !readBody(q, finder.posBytes, finder.motionAt, &r) || fabs(r.pos[0] - p.at[0]) > 16 || fabs(r.pos[2] - p.at[2]) > 16 || !readMotion(&r) || !lies(r, p, t)) continue; last[p.name] = q; missed.erase(p.name); *out = r; return true; }
    if (missed.size() > 512) missed.clear(); missed[p.name] = now; return false;
}
// how a loose piece lies: where its own zero is, and its axes. false: upright, or not known
static bool liesHow(const SBPlaced& p, double o[3], double ax[9]) {
    if (nails.count(p.name)) return false; BodyRef r; const TagDef* t = tagOf(p.id); if (!t || !bodyAny(p, &r)) return false; double up[3]; if (leans(r, up) < 0.03) return false; const rg::Q q = { r.q[0], r.q[1], r.q[2], r.q[3] }; const rg::V m = rg::turn(q, { t->mid[0], t->mid[1], t->mid[2] });
    for (int k = 0; k < 3; k++) { const rg::V a = rg::turn(q, { k == 0 ? 1. : 0., k == 1 ? 1. : 0., k == 2 ? 1. : 0. }); for (int j = 0; j < 3; j++) ax[3 * k + j] = a[j]; o[k] = r.pos[k] - m[k]; } return true;
}
static bool upright_(const BodyRef& r, double least) { double up[3]; return leans(r, up) < least; }
// ---- the game's own routines, for the one build that is known, their first bytes checked
struct GameText_ { const char* p; uint64_t n; char buf[16]; };
static uint8_t* gameAt_(uint32_t rva, const char* hex) { if (!ml->game_id || strcmp(ml->game_id, "8bc760ee0dcf")) return NULL; uint8_t* f = (uint8_t*)GetModuleHandleW(NULL) + rva; for (int i = 0; hex[2 * i]; i++) { unsigned v; if (sscanf(hex + 2 * i, "%2x", &v) != 1 || f[i] != v) return NULL; } return f; }
static std::string whyOf(const GameText_& w) { return w.p && w.n && w.n < 300 ? std::string(w.p, (size_t)w.n) : std::string("the game gave no reason"); }
static bool GameName_(uintptr_t site, int i, std::string* name) { uintptr_t L = 0, m = 0, p = 0; uint64_t n = 0; char b[96]; if (!rd(site + 0x15760, &L, 8) || !rd(L + 8 * (uint64_t)i, &m, 8) || !rd(m + 8, &p, 8) || !rd(m + 16, &n, 8) || n < 4 || n >= sizeof b || !rd(p, b, (size_t)n)) return false; name->assign(b, (size_t)n); return true; }
// a new one of this kind. The routine under the game's own "deliver beside me": that one asks first whether you sit in a machine, and here you do. 1: name is its name; 0: refused; -9: another build
static int GameMake_(uintptr_t site, const char* id, std::string* name, std::string* why) {
    typedef int (*Bring)(uintptr_t, int, const GameText_*, GameText_*, uint32_t); typedef void* (*Catalog)(void*); const Bring bring = (Bring)gameAt_(0x10BAC40, "415741564155415455575653"); const Catalog list = (Catalog)gameAt_(0x5837E0, "4157415641554154555756534881ec68"); if (!bring || !list) { *why = "this game build is not known"; return -9; }
    int me = 0; if (!rd(site + 0x15C14, &me, 4) || me < 0 || me > 63) return 0; struct { uint8_t* p; uint64_t n; uint64_t spare[4]; } rows; memset(&rows, 0, sizeof rows); list(&rows); if (!rows.p || rows.n > 8192) return 0;
    for (uint64_t i = 0; i < rows.n; i++) { uint8_t* r = rows.p + 0x20 * i; const char* row = *(const char* const*)r; if (!row || strcmp(row, id)) continue;
        GameText_ t; memset(&t, 0, sizeof t); t.n = strlen(id); if (t.n < sizeof t.buf) { memcpy(t.buf, id, t.n + 1); t.p = t.buf; } else t.p = id; static GameText_ no; memset(&no, 0, sizeof no); no.p = no.buf;
        uint16_t* type = (uint16_t*)(r + 0x18); const uint16_t was = *type; *type = 0x101; const int k = bring(site, me, &t, &no, 0); *type = was; if (k < 0) { *why = whyOf(no); return 0; } return GameName_(site, k, name) ? 1 : 0; }      // for this one order an attachment, as mods' items are, then what it was
    *why = std::string(id) + " is not in the game's catalogue"; return 0;
}
static bool GameTake_(uintptr_t site, uintptr_t machine, std::string* why) {      // off the site, as "send back" does it
    typedef int (*Send)(uintptr_t, int, GameText_*); typedef void (*Give)(uintptr_t, uint64_t, int); const Send send = (Send)gameAt_(0x10BF3A0, "5756534883ec404989ca4189d34c89c3"); const Give give = (Give)gameAt_(0x109EEE0, "4157415641554154555756534881ecb8"); if (!send || !give) { *why = "this game build is not known"; return false; }
    uintptr_t L = 0; uint64_t n = 0; int me = 0; if (!rd(site + 0x15760, &L, 8) || !rd(site + 0x15768, &n, 8) || n > 65536 || !rd(site + 0x15C14, &me, 4)) return false; std::vector<uintptr_t> m(n); if (!n || !rd(L, m.data(), n * 8)) return false; int i = -1; for (uint64_t k = 0; k < n; k++) if (m[k] == machine) i = (int)k; if (i < 0) return false;
    for (int go = 0; go < 2; go++) { static GameText_ no; memset(&no, 0, sizeof no); no.p = no.buf; if (send(site, i, &no) >= 0) return true; *why = whyOf(no); if (go) break; give(site, (uint64_t)i, me); }      // one that somebody else ordered is made the host's first
    return false;
}
static int (*makeBy)(uintptr_t, const char*, std::string*, std::string*) = &GameMake_; static bool (*takeBy)(uintptr_t, uintptr_t, std::string*) = &GameTake_;
// ---- what a piece is cut into
struct Want { std::string id, name; double pos[3]; rg::Q q; rg::V v, w; double piv[3], ax[3]; DWORD hinge; bool stands, ready; int end, t; double len, kg; std::string host; double slip = 0; };      // slip: how far the bite was from where the lengths of a metre part. end: 0 it was the piece's low end, 1 its high one, -1 neither. host: what that end is still bolted to
           // pos: of its body's middle; piv, ax: it hangs by its far end for a moment, and swings down about that
static rg::Q quatOf(const rg::V& x, const rg::V& y, const rg::V& z) {      // the turn that puts the axes x, y, z there
    const double t = x[0] + y[1] + z[2]; rg::Q q; if (t > 0) { const double s = 2 * sqrt(t + 1); q = { (y[2] - z[1]) / s, (z[0] - x[2]) / s, (x[1] - y[0]) / s, s / 4 }; } else if (x[0] > y[1] && x[0] > z[2]) { const double s = 2 * sqrt(1 + x[0] - y[1] - z[2]); q = { s / 4, (y[0] + x[1]) / s, (z[0] + x[2]) / s, (y[2] - z[1]) / s }; }
    else if (y[1] > z[2]) { const double s = 2 * sqrt(1 + y[1] - x[0] - z[2]); q = { (y[0] + x[1]) / s, s / 4, (z[1] + y[2]) / s, (z[0] - x[2]) / s }; } else { const double s = 2 * sqrt(1 + z[2] - x[0] - y[1]); q = { (z[0] + x[2]) / s, (z[1] + y[2]) / s, s / 4, (x[1] - y[0]) / s }; } return rg::norm(q);
}
static bool isMember(const char* id, const double* d, char* kind, int* axis) {      // long and slim: a column, a beam, a girder
    if (const CutDef* c = cutOf(id)) { *axis = c->kind == 'c' || c->kind == 'h' ? 1 : 2; *kind = c->kind; return c->kind == 'c' || c->kind == 'h' || c->kind == 'b' || c->kind == 'g'; }
    if (!strncmp(id, "stl_m_col", 9) || !strcmp(id, "stl_m_c1") || !strcmp(id, "stl_m_c2") || !strcmp(id, "stl_m_c3") || !strcmp(id, "stl_colm")) { *kind = 'c'; *axis = 1; return true; }
    if (!strncmp(id, "stl_m_beam", 10) && strcmp(id, "stl_m_beam_s")) { *kind = 'b'; *axis = 2; return true; }
    if (!strncmp(id, "stl_girder", 10) || !strncmp(id, "stl_cap", 7) || !strcmp(id, "stl_eave") || !strncmp(id, "stl_pipe", 8)) { *axis = d[0] > d[2] ? 0 : 2; *kind = !strcmp(id, "stl_eave") ? 'b' : 'g'; return d[*axis] > 2; } return false;
}
static int longest_(char k) { return k == 'c' || k == 'h' ? 4 : k == 'b' ? 7 : 5; }
// bite: where, in the piece's own axes. Nothing: it is small enough to haul
static std::vector<Want> cutUp(const SBPlaced& P, const BodyRef& r, const double bite[3]) {
    std::vector<Want> W; const TagDef* T = tagOf(P.id); if (!T) return W; double lo[3], hi[3], d[3], c[3]; sizeOf(P.id, lo, hi); const CutDef* own = cutOf(P.id); if (own) { lo[0] = -own->half[0]; hi[0] = own->half[0]; lo[1] = 0; hi[1] = own->half[1]; lo[2] = -own->half[2]; hi[2] = own->half[2]; } for (int k = 0; k < 3; k++) d[k] = hi[k] - lo[k], c[k] = (hi[k] + lo[k]) / 2;
    if (!own && colTall(P.id) > 0) lo[1] = 0, hi[1] = colTall(P.id) - 0.01, d[1] = hi[1], c[1] = hi[1] / 2;      // without its lifting eye
    const rg::Q Q = { r.q[0], r.q[1], r.q[2], r.q[3] }; const rg::V om = rg::turn(Q, { T->mid[0], T->mid[1], T->mid[2] }), O = { r.pos[0] - om[0], r.pos[1] - om[1], r.pos[2] - om[2] }; const rg::V v0 = { r.m.v[0], r.m.v[1], r.m.v[2] }, w0 = { r.m.w[0], r.m.w[1], r.m.w[2] };
    auto put = [&](const char* id, const rg::V& mid, const rg::Q& A) { const CutDef* D = cutOf(id); const TagDef* t = tagOf(id); if (!D || !t) return; Want w; w.id = id; const rg::V a = rg::add(mid, rg::turn(A, { t->mid[0], t->mid[1] - D->half[1] / 2, t->mid[2] })), g = rg::turn(Q, a); for (int k = 0; k < 3; k++) w.pos[k] = O[k] + g[k]; w.q = rg::norm(rg::qmul(Q, A)); w.w = w0; w.v = rg::add(v0, rg::cross(w0, { w.pos[0] - r.pos[0], w.pos[1] - r.pos[1], w.pos[2] - r.pos[2] })); w.hinge = 0; w.stands = w.ready = false; w.end = -1; w.t = 0; w.len = D->len; w.kg = D->kg; W.push_back(w); };
    static const rg::V E[3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }; char kind = 0; int ax = 2;
    if (isMember(P.id, d, &kind, &ax)) {
        const int N = own ? (int)own->len : (int)floor(d[ax] + 0.3); if (N < 2) return W; if (!own) for (int k = 0; k < 3; k++) if (k != ax) c[k] = T->mid[k];      // the middle of its section, not of the box round it and its lifting eye
        const rg::Q A = ax != 0 ? rg::Q{ 0, 0, 0, 1 } : quatOf({ 0, 0, -1 }, { 0, 1, 0 }, { 1, 0, 0 }); const int a = std::max(1, std::min(N - 1, (int)lround((bite[ax] - lo[ax]) * N / d[ax])));
        auto run = [&](int len, double from, int dir) { bool first = true; while (len > 0) { const int one = std::min(len, longest_(kind)); rg::V m = { c[0], c[1], c[2] }; if (ax == 1) m[0] = m[2] = 0; m[ax] = from + dir * one / 2.0; put(cutId(ax == 1 ? dir > 0 ? 'c' : 'h' : kind, one), m, A); if (first && !W.empty()) W.back().end = dir > 0 ? 0 : 1; first = false; from += dir * one; len -= one; } };      // from each end toward the bite: what is lost is lost there
        run(a, lo[ax], 1); run(N - a, hi[ax], -1); { const double b_ = std::max(.45, std::min(d[ax] - .45, bite[ax] - lo[ax])) - a * (own ? 1.0 : d[ax] / N); for (auto& w : W) if (w.end >= 0) w.slip = std::max(-.5, std::min(.5, b_)); } return W;
    }
    int t = 0; for (int k = 1; k < 3; k++) if (d[k] < d[t]) t = k; int u = (t + 1) % 3, v = (t + 2) % 3; if (d[u] > d[v]) std::swap(u, v);      // t: across the sheet; v: its long side
    if (own && kind != 't') { t = 1; u = 0; v = 2; } const bool sheet = own ? own->kind != 't' : d[t] < 1.7 && d[u] > 1.1 && d[v] > 2.4 && (!strncmp(P.id, "stl_m_", 6) || strstr(P.id, "wall") || strstr(P.id, "roof") || strstr(P.id, "slab") || !strcmp(P.id, "stl_gable")) && !strstr(P.id, "stair");
    if (sheet) {
        const char k = own ? own->kind : strstr(P.id, "roof") || strstr(P.id, "sky") ? 'r' : strstr(P.id, "deck") || strstr(P.id, "open") || strstr(P.id, "slab") || strstr(P.id, "ramp") ? 'd' : 'w'; rg::V Y = E[t], Z = E[v], X = rg::cross(Y, Z); int nu, nv, len;
        if (own) { if (own->len < 2) return W; if (own->len >= 4) nu = 1, nv = 2, len = 2; else nu = 1, nv = 2, len = 1; }      // 2 x 4 is cut across, into 2 x 2, and that into 2 x 1
        else { nu = std::max(1, (int)lround(d[u] / 2)); nv = std::max(1, (int)lround(d[v] / 4)); len = d[v] / nv < 3 ? 2 : 4; if (nu * nv > 8) nu = std::max(1, 8 / nv); }
        const rg::Q A = quatOf(X, Y, Z); for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) { rg::V m; m[t] = own ? c[t] : lo[t] + (k == 'd' ? std::min(d[t], 0.3) : std::min(d[t], 0.3)) / 2; if (!own && k == 'w') m[t] = 0; m[u] = lo[u] + d[u] * (i + .5) / nu; m[v] = lo[v] + d[v] * (j + .5) / nv; put(cutId(k, len), m, A); } return W;
    }
    if (own && own->len < 2) return W; const double kg = own ? own->kg : T->kg; const int big = own ? 0 : std::min(4, (int)(kg / 1500)), little = own ? 3 : big ? 0 : std::max(1, std::min(2, (int)lround(kg / 500))), n = big + little; int a = 0; for (int k = 1; k < 3; k++) if (d[k] > d[a]) a = k;      // what is no beam and no sheet: tangles, along its longest side
    for (int i = 0; i < n; i++) { rg::V m = { c[0], c[1], c[2] }; m[a] = lo[a] + d[a] * (i + .5) / n; put(cutId('t', big ? 2 : 1), m, { 0, 0, 0, 1 }); } return W;
}
// ---- the work itself: ordered in the frame, as the loader orders, set down in the tick
struct CutJob { std::string from; std::vector<Want> w; DWORD at; int stage; size_t made; std::string why; bool taken; }; static std::vector<CutJob> jobs_; static SRWLOCK jobLock = SRWLOCK_INIT; static int cutHere = 1;      // cutHere 0: this build cannot make new pieces, so a second bite takes the piece away, as in 1.2.29
static void CutFrame(uintptr_t site) {
    if (!site || guest_) return; AcquireSRWLockExclusive(&jobLock); int left = 2;
    for (auto& j : jobs_) {
        while (j.stage == 0 && left > 0) { left--; Want& w = j.w[j.made]; std::string why; const int k = makeBy(site, w.id.c_str(), &w.name, &why); if (k == 1) { if (++j.made == j.w.size()) j.stage = 1, j.at = GetTickCount(); continue; } if (k == -9) cutHere = 0; j.why = why; static int no; if (no++ < 20) ml->Log(MOD, "shear: %s did not come: %s", w.id.c_str(), why.c_str()); j.w.resize(j.made); j.stage = j.made ? 1 : 9; j.at = GetTickCount(); }
        if (j.stage == 2) { const int p = byName(siteN_, j.from); std::string why; j.taken = p >= 0 && takeBy(site, all[p].machine, &why); if (!j.taken) ml->Log(MOD, "shear: %s could not be taken away: %s", j.from.c_str(), p < 0 ? "it is gone" : why.c_str()); j.stage = 3; }
        if (j.stage == 8) { for (auto& w : j.w) { const int p = byName(siteN_, w.name); std::string why; if (p >= 0) takeBy(site, all[p].machine, &why); } j.stage = 9; }      // the old one stays, so the new ones go again
    }
    ReleaseSRWLockExclusive(&jobLock);
}
static bool cutting_(const std::string& name) { for (auto& j : jobs_) if (j.from == name && j.stage < 9) return true; return false; }
