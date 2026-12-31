// Cutting. The shear on an excavator says where its jaws are (stl_shear_step.luau, through the grid's stl_grid.shear); this finds the piece in them, lets it
// hold out as long as its weight says, and cuts it. What comes down with it is what the kit's own rules of building say: a piece that could not have been
// bolted without the one that is gone does not stay up without it. It comes down a wave at a time, from the cut outward. The host's game does it.
struct ShearAsk { double at[3], along[3]; DWORD when; }; static ShearAsk shearAsk; static SRWLOCK shearLock = SRWLOCK_INIT;
struct ShearSay { int state; std::string text, name; double pay; DWORD when; }; static ShearSay shearSay;      // 0 nothing there, 1 biting, 2 through, 3 a loose piece cut up: take it away and pay for it
// what the game's thread told last. A result is given out once
extern "C" __declspec(dllexport) int STL_ShearV1(const double at[3], const double along[3], char* text, int nt, char* name, int nn, double* pay) {
    const DWORD now = GetTickCount(); AcquireSRWLockExclusive(&shearLock); memcpy(shearAsk.at, at, 24); memcpy(shearAsk.along, along, 24); shearAsk.when = now ? now : 1; ShearSay s; if (now - shearSay.when < 400) s = shearSay; else s.state = 0, s.pay = 0; if (shearSay.state > 1) shearSay = ShearSay(); ReleaseSRWLockExclusive(&shearLock);
    snprintf(text, nt, "%s", s.text.c_str()); snprintf(name, nn, "%s", s.name.c_str()); if (pay) *pay = s.pay; return s.state;
}
static int siteN_;      // how many pieces the last tick saw
static std::map<std::string, std::pair<double, DWORD>> slip_;      // of a cut end that is still bolted: how far off the bite was, and when (bend.h)
#include "cut.h"
#include "lump.h"
struct Fall { std::string name; DWORD at; int stage; double v[3], w; double last; bool hit; double out[2]; DWORD pull; int tries = 0; double piv[3] = { 0, 0, 0 }, ax[3] = { 0, 0, 0 }; DWORD hinge = 0; bool fresh = false; };      // out, pull: the cut piece is torn out from under what it carried, that way and for so long
static std::vector<Fall> falls_; static std::set<std::string> scrap_;      // scrap: cut through, no bolt holds it any more
static bool isScrap(const char* name) { return !scrap_.empty() && scrap_.count(name); }
static double hugFar(const SBPlaced& p, const double* w, double* own = NULL) {      // how far this point is from the piece, 0 in it, however it lies. own: the point in the piece's own axes
    double o[3]; BodyRef R; const TagDef* T = tagOf(p.id); if (T && !nails.count(p.name) && bodyAny(p, &R)) { const rg::Q q = { R.q[0], R.q[1], R.q[2], R.q[3] }; const rg::V a = rg::turn(rg::conj(q), { w[0] - R.pos[0], w[1] - R.pos[1], w[2] - R.pos[2] }); for (int k = 0; k < 3; k++) o[k] = a[k] + T->mid[k]; }
    else { const double c = cos(p.yaw), s = sin(p.yaw), r[3] = { w[0] - p.at[0], w[1] - p.at[1], w[2] - p.at[2] }; o[0] = r[0] * c - r[2] * s; o[1] = r[1]; o[2] = r[0] * s + r[2] * c; } if (own) memcpy(own, o, sizeof o); const Shape* S = shapeOf(p.id); if (!S) return 1e9; double best = 1e9;
    for (int k = 0; k < S->n; k++) { const HugBox& b = HUGS[S->first + k]; double d = 0; for (int a = 0; a < 3; a++) { const double e = std::max(0.0, std::max(b.lo[a] - o[a], o[a] - b.hi[a])); d += e * e; } best = std::min(best, sqrt(d)); } return best;
}
static double kgOf(const SBPlaced& p) { if (const TagDef* t = tagOf(p.id)) if (t->kg > 1) return t->kg; BodyRef r; if (bodyOf(p, &r) && r.m.perKg > 1e-7) return 1 / (double)r.m.perKg; return 800; }
static bool uncut(const char* id) { return !strncmp(id, "stl_f2_", 7) || !strncmp(id, "stl_f3_", 7) || !strncmp(id, "stl_fe_", 7) || !strncmp(id, "stl_fw_", 7) || !strncmp(id, "stl_d_", 6); }
// would this piece still stand where it is bolted, with what is bolted now? Its own nail is out of the way while it is asked
static bool upStill(int n, const std::string& name, const Nail& k, const std::set<std::string>& gone) {
    const int p = byName(n, name), h = byName(n, k.host); if (p < 0 || h < 0 || all[h].moving) return false; if (gone.count(k.host)) return false; double t[3]; aim(n, all[p], all[h], SLOTS[k.slot], t, false); return allowed_(n, all[h], SLOTS[k.slot], t);
}
// the piece is cut: who else comes down. order: the names, a wave each
static void comesDown(int n, const std::string& cut, std::vector<std::pair<std::string, int>>* order) {
    const int c = byName(n, cut); if (c < 0) return; double from[3]; memcpy(from, all[c].at, sizeof from); std::set<std::string> gone; std::map<std::string, Nail> watch;
    // those that stood by the rules before. One that never did is held by something else, and is left alone
    for (auto& k : nails) { const int p = byName(n, k.first); if (p < 0 || k.first == cut || hypot(all[p].at[0] - from[0], all[p].at[2] - from[2]) > 70) continue; watch[k.first] = k.second; }
    for (auto it = watch.begin(); it != watch.end();) { nails.erase(it->first); const bool ok = upStill(n, it->first, it->second, gone) || strained_.count(it->first); nails[it->first] = it->second; if (ok) ++it; else it = watch.erase(it); }
    nails.erase(cut); gone.insert(cut); std::vector<std::array<double, 3>> edge = { { from[0], from[1], from[2] } };
    for (int wave = 1; wave < 40 && !edge.empty() && !watch.empty(); wave++) {
        std::vector<std::string> now_; for (auto& w : watch) { const int p = byName(n, w.first); bool near_ = false; for (auto& e : edge) near_ |= hypot(all[p].at[0] - e[0], all[p].at[2] - e[2]) < 26; if (!near_) continue; const Nail k = nails[w.first]; nails.erase(w.first); const bool ok = upStill(n, w.first, k, gone); nails[w.first] = k; if (!ok) now_.push_back(w.first); }
        edge.clear(); for (auto& q : now_) { const int p = byName(n, q); edge.push_back({ all[p].at[0], all[p].at[1], all[p].at[2] }); nails.erase(q); watch.erase(q); gone.insert(q); order->push_back({ q, wave }); }
    }
}
static void single(const std::string& name, const rg::V& out, DWORD now, bool awake) {      // one part that comes down by itself. A wall or a post that still stands topples outward: it would stay standing, and carry the rest
    const int p = byName(siteN_, name); if (p < 0) return; Fall f; f.pull = 0; f.out[0] = f.out[1] = 0; f.name = name; f.at = now + (awake ? 0 : 1); f.stage = awake ? 2 : 0; f.hit = false; f.last = awake ? 3 : 0; f.v[0] = out[0] * .3; f.v[1] = 0; f.v[2] = out[2] * .3; f.w = (rnd_() - 0.5) * 0.7; double b[3], t[3]; sizeOf(all[p].id, b, t); const double X = t[0] - b[0], Y = t[1] - b[1], Z = t[2] - b[2]; const bool post = Y > std::max(X, Z), wall = !post && Y > 1.5 && std::min(X, Z) < 0.9; BodyRef r;
    if ((post || wall) && bodyAny(all[p], &r) && upright_(r, 0.5)) { double w[2] = { out[0], out[2] }; if (wall) { const double C = cos(all[p].yaw), S = sin(all[p].yaw), nx = X < Z ? C : S, nz = X < Z ? -S : C, g = w[0] * nx + w[1] * nz < 0 ? -1 : 1; w[0] = g * nx; w[1] = g * nz; } const double e = hypot(w[0], w[1]); if (e > 0.1) f.out[0] = w[0] / e, f.out[1] = w[1] / e, f.pull = 440; }
    falls_.push_back(f);
}
// the two ends of a long piece that stands or lies as it was built, on the map
static bool endsOf(const SBPlaced& p, double e[2][3], int* axis = NULL) {
    double lo[3], hi[3], d[3]; sizeOf(p.id, lo, hi); for (int k = 0; k < 3; k++) d[k] = hi[k] - lo[k]; char kind; int ax; if (!isMember(p.id, d, &kind, &ax)) return false; if (axis) *axis = ax;
    for (int g = 0; g < 2; g++) { double o[3]; for (int k = 0; k < 3; k++) o[k] = (lo[k] + hi[k]) / 2; o[ax] = g ? hi[ax] - .05 : lo[ax] + .05; SB_World(p.at, p.yaw, o, e[g]); } return true;
}
static bool nearEnd_(int a, int b) { if (!cutOf(all[a].id) || cutOf(all[b].id)) return false; double e[2][3]; return endsOf(all[a], e) && (hugFar(all[b], e[0]) < 0.6 || hugFar(all[b], e[1]) < 0.6); }
static bool lies_(int a, int b) {      // a floor or a roof on a beam under it
    const FrameTop* f = frameTop(all[a].id); if (!f || strncmp(all[b].id, "stl_m_beam", 10) || fabs(all[a].at[1] - .5 - all[b].at[1]) > .2) return false; const double dx = all[b].at[0] - all[a].at[0], dz = all[b].at[2] - all[a].at[2], C = cos(all[a].yaw), S = sin(all[a].yaw); return fabs(dx * C - dz * S) < f->hx + .4 && fabs(dx * S + dz * C) < f->hz + .4;
}
static bool tied_(int n, int a, int b) { auto k = nails.find(all[a].name); if (k != nails.end() && k->second.slot == KEEP && k->second.host == all[b].name) return true; return meets_(n, a, b) || meets_(n, b, a) || nearEnd_(a, b) || nearEnd_(b, a) || lies_(a, b) || lies_(b, a); }
static bool solid_(int j) { return !all[j].moving && ours(all[j].id) && !cutOf(all[j].id) && strcmp(all[j].id, "stl_scrap") && (!isPanel(all[j].id) || nails.count(all[j].name)); }      // it stands by itself, or is bolted
// what this end is bolted to: the nearest that stands, and only then one that is about to come down (also)
static int gripAt(int n, int c, const double* at, const std::set<std::string>& also) {
    int best = -1; double d = 0.6; for (int pass = 0; pass < 2 && best < 0; pass++) for (int j = 0; j < n; j++) { if (j == c || !near_(c, j) || cutOf(all[j].id) || all[j].moving || (pass ? !also.count(all[j].name) : !solid_(j))) continue; const double e = hugFar(all[j], at); if (e < d) d = e, best = j; } return best;
}
static void keepIt(const std::string& name, const double* at, float yaw, const std::string& host, int full, DWORD now) {      // bolted to that one, right where it is
    Kept k; memcpy(k.at, at, sizeof k.at); k.yaw = yaw; k.host = host; kept_[name] = k; keptNew = true; Nail q = { host, KEEP, 0, now, now, true, full, full }; q.pinned = true; nails[name] = q;
}
static double outside_(std::vector<std::array<double, 2>> P, double x, double z) {      // how far this point is from the area between those: what overhangs pulls the bolts out much sooner
    if (P.empty()) return 0; double best = 1e9; bool in = false; const size_t n = P.size(); for (size_t a = 0; a < n; a++) for (size_t b = a; b < n; b++) { const double dx = P[b][0] - P[a][0], dz = P[b][1] - P[a][1], l = dx * dx + dz * dz, t = l > 0 ? std::max(0.0, std::min(1.0, ((x - P[a][0]) * dx + (z - P[a][1]) * dz) / l)) : 0; best = std::min(best, hypot(P[a][0] + t * dx - x, P[a][1] + t * dz - z)); }
    std::vector<double> A; for (auto& p : P) if (hypot(p[0] - x, p[1] - z) > 1e-6) A.push_back(atan2(p[1] - z, p[0] - x)); std::sort(A.begin(), A.end()); double gap = 0; for (size_t k = 0; k < A.size(); k++) gap = std::max(gap, k + 1 < A.size() ? A[k + 1] - A[k] : A[0] + 6.283185307 - A[k]); in = A.size() > 2 && gap < 3.14159; return in ? 0 : best;
}
struct CutResult { int down, held; double load, cap; int pieces; int stay = 0; };      // stay: of the new pieces, those whose own end is still bolted
// the piece is cut at bite (its own axes). What stood on it is weighed against the bolts that are left
static CutResult CutThrough(uintptr_t site, int n, const std::string& name, DWORD now, const char* who, const double* bite = NULL, bool cutIt = true) {      // cutIt false: it was knocked out by what fell, and is not cut
    CutResult R = { -1, 0, 0, 0, 0 }; const int c = byName(n, name); if (c < 0) return R; const bool bolted = nails.count(name) != 0; if (!bolted && !cutHere) return R; R.down = 0; const std::map<std::string, Nail> had(nails.begin(), nails.end());
    double lo[3], hi[3]; sizeOf(all[c].id, lo, hi); double mid[3] = { (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2 }; if (!bite) bite = mid; double d[3] = { hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2] }; char kind = 0; int ax = 1; const bool slim = isMember(all[c].id, d, &kind, &ax);
    std::vector<std::pair<std::string, int>> L; if (bolted) comesDown(n, name, &L); nails.erase(name); strained_.erase(name); std::set<std::string> down; for (auto& q : L) down.insert(q.first), nails.erase(q.first);
    // the piece itself, and what each half of it is still bolted to: the foot of a column stays on its plate, its head stays on the beams it carried, a beam's halves stay on their posts
    BodyRef r; CutJob j; if (cutIt && cutHere && bodyAny(all[c], &r) && (slim || !bolted)) j.w = cutUp(all[c], r, bite); R.pieces = (int)j.w.size(); int half[2] = { -1, -1 }, on[2] = { -1, -1 };
    if (bolted && slim && !j.w.empty()) { double e[2][3]; endsOf(all[c], e); for (size_t k = 0; k < j.w.size(); k++) if (j.w[k].end >= 0) half[j.w[k].end] = (int)k; for (int g = 0; g < 2; g++) { if (half[g] < 0) continue; if (g == 0 && ax == 1 && had.at(name).slot != KEEP) { const int h = byName(n, had.at(name).host); if (h >= 0 && !all[h].moving && !down.count(all[h].name)) on[g] = h; } if (on[g] < 0) on[g] = gripAt(n, c, e[g], down); } }
    // which of them hang together, and by how many bolted ends they hang on what still stands
    std::vector<int> I; for (auto& q : L) { const int p = byName(n, q.first); if (p >= 0) I.push_back(p); } std::vector<int> g(I.size()); for (size_t k = 0; k < g.size(); k++) g[k] = (int)k; auto root = [&](int k) { while (g[k] != k) k = g[k] = g[g[k]]; return k; };
    auto kept = [&](int a, int b) { auto k = had.find(all[a].name); return k != had.end() && k->second.slot == KEEP && k->second.host == all[b].name; }; auto tied = [&](int a, int b) { return kept(a, b) || kept(b, a) || tied_(n, a, b); };
    std::vector<Joint_> J; for (size_t a = 0; a < I.size(); a++) for (size_t b = a + 1; b < I.size(); b++) if (near_(I[a], I[b]) && tied(I[a], I[b])) J.push_back({ (int)a, (int)b }), g[root((int)a)] = root((int)b);
    std::map<int, std::vector<int>> C; for (size_t k = 0; k < g.size(); k++) C[root((int)k)].push_back((int)k);
    for (auto& m : C) {
        std::vector<std::array<double, 2>> feet; double kg = 0, ends = 0, ties = 0, M[2] = { 0, 0 }, E[2] = { 0, 0 }; for (int k : m.second) { const SBPlaced& p = all[I[k]]; const double w = kgOf(p); kg += w; double l[3], h[3], o[3], wd[3]; sizeOf(p.id, l, h); for (int q = 0; q < 3; q++) o[q] = (l[q] + h[q]) / 2; SB_World(p.at, p.yaw, o, wd); M[0] += w * wd[0]; M[1] += w * wd[2]; const double e0 = ends; for (int q = 0; q < n; q++) { if (q == c || q == I[k] || !near_(I[k], q) || down.count(all[q].name) || !solid_(q)) continue; if (tied(I[k], q)) { ends++; feet.push_back({ all[q].at[0], all[q].at[2] }); double jl[3], jh[3]; sizeOf(all[q].id, jl, jh); for (int x = 0; x < 3; x++) o[x] = (jl[x] + jh[x]) / 2; SB_World(all[q].at, all[q].yaw, o, wd); E[0] += wd[0]; E[1] += wd[2]; } } ties += ends - e0; const int full = fullOf(p.id), wall = frameKind(p.id) == 2 ? 2 : 1; ends = e0 + (strained_.count(p.name) ? 0.5 : 1) * std::min(wall * (ends - e0), (double)wall * std::max(1, count_(full))); }      // no more than it has ends or edges; a wall is bolted to a post from top to bottom. Bolts that have already taken over from a cut post are stretched, and are good for half
        M[0] /= kg; M[1] /= kg; if (ties) E[0] /= ties, E[1] /= ties; else E[0] = all[c].at[0], E[1] = all[c].at[2]; rg::V out = { M[0] - E[0], 0, M[1] - E[1] }; const double e = rg::len(out); if (e > 1) out = rg::mul(out, 1 / e); else if (e < .02) out = { .02, 0, .01 }; /* in the middle of a building it goes straight down */ bool mine = false; for (int q = 0; q < 2; q++) if (on[q] >= 0 && (ax == 1 || q == 0)) for (int k : m.second) if (I[k] == on[q]) kg += j.w[half[q]].kg, mine = true;      // the half that hangs on them weighs too
        const double cap = ends * boltKg / (1 + 0.25 * outside_(feet, M[0], M[1])); R.load += kg; R.cap += cap;
        if (kg <= cap * yields()) {      // they hold, or sag and hold. Each hangs on one that still stands, or on one that does so already; first by the places the kit knows, then simply by what it is bolted to
            std::set<int> safe; std::vector<int> left = m.second; auto good = [&](int q) { return q >= 0 && q != c && ((solid_(q) && !down.count(all[q].name)) || safe.count(q)); };
            for (bool any = true; any && !left.empty();) {
                any = false; for (size_t x = 0; x < left.size();) {
                    const int me = I[left[x]]; const std::string q = all[me].name; Nail N = had.at(q); const int h = byName(n, N.host); bool ok = good(h) && (N.slot == KEEP || meets_(n, me, h));
                    for (int q2 = 0; q2 < n && !ok; q2++) { if (q2 == me || !near_(me, q2) || !good(q2)) continue; for (int s : slotsOf(all[me].id)) { if (strcmp(SLOTS[s].host, all[q2].id)) continue; double t[3]; aim(n, all[me], all[q2], SLOTS[s], t, false); if (dist(all[me].at, t) < 0.09 && (SLOTS[s].face == 7 || turn(all[me].yaw, yawOf(all[q2], SLOTS[s])) < 0.06)) { N.host = all[q2].name; N.slot = s; ok = true; break; } } }
                    if (!ok) { x++; continue; } N.told = true; if (N.slot != KEEP) kept_.erase(q); nails[q] = N; strained_.insert(q); safe.insert(me); R.held++; left.erase(left.begin() + x); any = true; }
                for (size_t x = 0; x < left.size() && !any; x++) { const int me = I[left[x]]; for (int q = 0; q < n && !any; q++) if (q != me && near_(me, q) && good(q) && tied(me, q)) { const std::string nm = all[me].name; const Nail N = had.at(nm); keepIt(nm, all[me].at, all[me].yaw, all[q].name, fullOf(all[me].id), now); nails[nm].mask = N.mask; nails[nm].corners = N.corners; strained_.insert(nm); safe.insert(me); R.held++; left.erase(left.begin() + x); any = true; } }
            }
            for (int k : left) { const std::string& q = all[I[k]].name; remember(all[I[k]], 0); Strain s; s.p = { q }; s.at = now; s.due = now + 150 + (DWORD)(500 * rnd_()); s.creak = now + 99999; s.load = s.cap = 0; s.out = out; strains_.push_back(s); R.down++; }
            if (R.held) { SndAll("groan", all[I[m.second[0]]].at, 1); for (int k = 1; k < 3; k++) if (k < (int)m.second.size()) Snd("bolt", all[I[m.second[k]]].at, 0.5, 200 + 420 * k); }      // they take the load: it is heard
            continue; }
        std::vector<std::string> P; for (int k : m.second) P.push_back(all[I[k]].name);
        Strain s; s.p = P; s.at = now; const double q_ = cap > 0 ? kg / cap / yields() : 99; s.due = now + (DWORD)std::max(mine ? 1500.0 : P.size() > 1 ? 900.0 : 120.0, std::min(5000.0, 5200 / pow(q_, 2.2))); s.creak = now + 150; s.load = kg; s.cap = cap; s.out = out; std::map<int, int> to; for (size_t k = 0; k < m.second.size(); k++) to[m.second[k]] = (int)k; for (auto& x : J) if (to.count(x.a) && to.count(x.b)) s.j.push_back({ to[x.a], to[x.b] });
        for (int k : m.second) { const SBPlaced& p = all[I[k]]; remember(p, 0); strained_.erase(p.name); kept_.erase(p.name); s.home[p.name] = { { p.at[0], p.at[1], p.at[2] }, p.yaw }; } strains_.push_back(s); R.down += (int)P.size();
    }
    kept_.erase(name); if (bolted) remember(all[c], 0); if (cutIt) scrap_.insert(name); double at[3]; { double b_[3]; memcpy(b_, bite, sizeof b_); SB_World(all[c].at, all[c].yaw, b_, at); }
    if (bolted && slim && ax == 1 && R.load > 0) { DWORD due = 0; for (auto& s : strains_) if (s.at == now && s.load > 0 && (!due || (int)(s.due - due) > 0)) due = s.due; sagAdd(n, name, at, R.cap > 0 ? R.load / R.cap : 2, now, due); }      // what hung on this post dips toward where it was
    if (!j.w.empty()) {
        j.from = name; j.at = now; j.stage = 0; j.made = 0; j.taken = false; const bool post = slim && ax == 1 && bolted && upright_(r, 0.3); double push[2] = { rnd_() - .5, rnd_() - .5 }; { double me[3]; if (ml->PlayerPos(site, me)) push[0] = all[c].at[0] - me[0], push[1] = all[c].at[2] - me[2]; const double l = std::max(.01, hypot(push[0], push[1])); push[0] /= l; push[1] /= l; }
        for (int q = 0; q < 2; q++) if (half[q] >= 0 && on[q] >= 0) { Want& w = j.w[half[q]]; if (ax == 1 || w.kg <= boltKg * 3.6 / w.len) w.host = all[on[q]].name, R.stay++; }      // a long arm on one row of bolts tears them out
        for (auto& w : j.w) {
            if (!w.host.empty()) { w.v = w.w = { 0, 0, 0 }; continue; }
            if (post) { const double cutY = all[c].at[1] + bite[1]; if (w.pos[1] < cutY && w.end == 0) w.stands = true, w.v = w.w = { 0, 0, 0 }; else w.v = { push[0] * .5, -.3, push[1] * .5 }, w.w = { push[1] * .5, 0, -push[0] * .5 }; }
            else if (slim && bolted) {      // too long for the bolts of its one end: it swings down about them, and they go
                const rg::V dir = rg::turn(w.q, { 0, 0, 1 }), toCut = { at[0] - w.pos[0], 0, at[2] - w.pos[2] }; const double g_ = dir[0] * toCut[0] + dir[2] * toCut[2] < 0 ? 1 : -1, hl = cutOf(w.id.c_str())->half[2]; for (int k = 0; k < 3; k++) w.piv[k] = w.pos[k] + g_ * hl * dir[k]; const rg::V arm = { w.pos[0] - w.piv[0], 0, w.pos[2] - w.piv[2] }; const double l = rg::len(arm);
                if (w.end >= 0 && on[w.end] >= 0 && l > .3) { const rg::V a = rg::cross({ 0, 1, 0 }, rg::mul(arm, 1 / l)); for (int k = 0; k < 3; k++) w.ax[k] = a[k]; w.hinge = 650; } }
            else if (!bolted) { const rg::V a = { w.pos[0] - at[0], 0, w.pos[2] - at[2] }; const double l = std::max(.3, rg::len(a)); w.v = rg::add(w.v, a, .5 / l); w.v[1] += .25; } }
        AcquireSRWLockExclusive(&jobLock); jobs_.push_back(j); ReleaseSRWLockExclusive(&jobLock);
    } else if (bolted) { const rg::V out = { rnd_() - .5, 0, rnd_() - .5 }; single(name, out, now, false); if (!falls_.empty() && falls_.back().name == name) { Fall& f = falls_.back(); double m[2] = { 0, 0 }; int k = 0; for (int p : I) m[0] += all[p].at[0], m[1] += all[p].at[2], k++; double o[2] = { k ? all[c].at[0] - m[0] / k : 0, k ? all[c].at[2] - m[1] / k : 0 }, l = hypot(o[0], o[1]); if (l < .6) { double me[3]; if (ml->PlayerPos(site, me)) o[0] = me[0] - all[c].at[0], o[1] = me[2] - all[c].at[2]; else o[0] = 1, o[1] = .3; l = std::max(.01, hypot(o[0], o[1])); } if (d[1] > 1.5 && std::min(d[0], d[2]) < .9 && f.pull) { const double s_ = f.out[0] * o[0] + f.out[1] * o[1] < 0 ? -1 : 1; f.out[0] *= s_; f.out[1] *= s_; } } }
    ml->Log(MOD, "shear: %s cut %s by %s: %d new pieces, %d of them still bolted; %.1f t hang on %.1f t of bolts, %d come down, %d are held", name.c_str(), !cutIt ? "loose" : bolted ? "through" : "up", who, R.pieces, R.stay, R.load / 1000, R.cap / 1000, R.down, R.held); SndAll(cutIt ? "crack" : "bolt", at, cutIt ? std::min(1.4, .8 + kgOf(all[c]) / 4000) : 1); return R;
}
// what falls takes along what it hits: a bolted piece that is pushed well off its place is torn off, and what stood on that one is asked again
static void KnockTick(uintptr_t site, int n, DWORD now) {
    static DWORD till, last; static int many; if (!lumps_.empty()) till = now + 2500; if (!till) return; const bool end = (int)(now - till) > 0; const bool after = end && many >= 100; if (after && now - till > 8000) { till = 0; many = 0; return; } if (now - last < (after ? 400u : 90u)) return; if (after) last = now; else if (many >= 30) { if (end) many = 100; return; } double worst = 0.45; std::string who;
    for (auto& k : nails) { const int p = byName(n, k.first), h = byName(n, k.second.host); if (p < 0 || h < 0 || !k.second.mask || (!end && now - k.second.since < 3000)) continue; bool close_ = false; for (auto& L : lumps_) close_ |= hypot(all[p].at[0] - L.p[0].at[0], all[p].at[2] - L.p[0].at[2]) < 26; if (!close_ && !lumps_.empty()) continue; double t[3]; aim(n, all[p], all[h], SLOTS[k.second.slot], t, false); const double g = dist(all[p].at, t); if (after && g > .12 && k.second.tries >= 2) { who = k.first; worst = g; break; } if (end && g > (after ? .06 : .03) && g < (after ? 1.2 : .22)) { SB_Put(site, all[p].machine, t, SLOTS[k.second.slot].face != 7 ? yawOf(all[h], SLOTS[k.second.slot]) : all[p].yaw); Nail& N = k.second; N.since = N.last = now; N.old_ = false; N.pinTill = 0; N.falls = 0; N.hold = 0; N.puts = 0; N.tries = after ? N.tries + 1 : 0; N.told = N.pinned = true; continue; } if (!after && g > (end ? .22 : worst) && g < 3 && g > worst - (end ? .23 : 0)) worst = g, who = k.first; }      // when it is quiet again, what was only nudged is set straight
    if (who.empty()) { if (end) many = 100; return; } last = now; if (!after) many++; CutThrough(site, n, who, now, "what fell on it", NULL, false);
}
static void CutTick(uintptr_t site, int n, DWORD now) {
    AcquireSRWLockExclusive(&jobLock);
    for (size_t k = 0; k < jobs_.size();) {
        CutJob& j = jobs_[k]; const int old_ = byName(n, j.from);
        if (j.stage == 1) {      // they are here: up, out of the way, and awake. Till then nobody says that they are ours, or the put is thrown away
            int ready = 0, here = 0, up_ = 0; for (size_t i = 0; i < j.w.size(); i++) {
                Want& w = j.w[i]; const int p = byName(n, w.name); if (p < 0) continue; here++; scrap_.insert(w.name); BodyRef r; const bool b = bodyAny(all[p], &r), up = all[p].at[1] > w.pos[1] + 15; up_ += up;
                if (up && b && awake_(r) && w.t > 8) w.ready = true; if (w.ready) { ready++; SB_Mine(site, all[p].machine); if (b && awake_(r)) { const float V[3] = { 0, (float)(9.81 / 60 - .3), 0 }, Z[3] = { 0, 0, 0 }; wr(r.motion, V, 12); wr(r.motion + 16, Z, 12); } }      // it sinks slowly: one that is kept quite still falls asleep
                else if (up && b && czHolds(r)) { SB_Mine(site, all[p].machine); w.t++; }      // CZ has it up there: it lets go when it is told
                else { quiet_.insert(w.name); if (w.t++ % 45 == 2) { const double a[3] = { w.pos[0], w.pos[1] + 40 + 6.0 * i, w.pos[2] }; SB_Put(site, all[p].machine, a, 0); } } }
            if (here && ready == (int)j.w.size()) j.stage = 2; else if (now - j.at > 4000) { ml->Log(MOD, "shear: of %zu pieces %d came, %d were moved, %d are awake", j.w.size(), here, up_, ready); j.why = "they could not be moved"; j.stage = here == (int)j.w.size() && up_ == here ? 2 : here ? 8 : 9; } }      // none of the old one is taken away before the new ones can take its place
        else if (j.stage == 3) {
            if (!j.taken && old_ >= 0) { j.stage = 8; k++; continue; }
            for (auto& w : j.w) {
                const int p = byName(n, w.name); if (p < 0) continue; BodyRef r; const bool live = bodyAny(all[p], &r) && awake_(r); const TagDef* T = tagOf(w.id.c_str()); const rg::V z = rg::turn(w.q, { 0, 0, 1 }), m = rg::turn(w.q, { T->mid[0], T->mid[1], T->mid[2] }); const float yaw = (float)atan2(z[0], z[2]); const double foot[3] = { w.pos[0] - m[0], w.pos[1] - m[1], w.pos[2] - m[2] };
                if (live) {      // its place, its turn, its speed, straight into the body: the game's own put-down only knows upright
                    const float Q[4] = { (float)w.q[0], (float)w.q[1], (float)w.q[2], (float)w.q[3] }, V[3] = { (float)w.v[0], (float)w.v[1], (float)w.v[2] }, W[3] = { (float)w.w[0], (float)w.w[1], (float)w.w[2] }; if (finder.posBytes == 32) wr(r.at, w.pos, 24); else { const float X[3] = { (float)w.pos[0], (float)w.pos[1], (float)w.pos[2] }; wr(r.at, X, 12); } wr(r.at + finder.posBytes, Q, 16); wr(r.motion, V, 12); wr(r.motion + 16, W, 12); }
                memcpy(all[p].at, foot, sizeof foot); all[p].yaw = yaw; const int h = w.host.empty() ? -1 : byName(n, w.host); bool on = h >= 0 && !all[h].moving && solid_(h); for (auto& s : strains_) for (auto& q : s.p) on |= q == w.host;
                if (on) { keepIt(w.name, foot, yaw, w.host, 1, now); if (w.end >= 0) slip_[w.name] = { w.slip, now }; if (!live) SB_Put(site, all[p].machine, foot, yaw); continue; }      // its own end is still bolted
                Fall f; f.fresh = true; f.name = w.name; f.at = now; f.stage = live ? 2 : 0; f.hit = false; f.last = 0; f.pull = 0; f.out[0] = f.out[1] = f.w = 0; for (int c = 0; c < 3; c++) f.v[c] = w.v[c]; if (live && w.hinge) { f.hinge = w.hinge; memcpy(f.piv, w.piv, 24); memcpy(f.ax, w.ax, 24); } if (!live) { rouse_[w.name] = 13; quiet_.insert(w.name); SB_Put(site, all[p].machine, foot, yaw); } falls_.push_back(f); }
            scrap_.erase(j.from); j.stage = 4; j.at = now; }
        else if (j.stage == 4 && now - j.at > 1500) {      // where they are now, for the log
            for (auto& w : j.w) { const int p = byName(n, w.name); BodyRef r; const bool b = p >= 0 && bodyAny(all[p], &r); ml->Log(MOD, "shear: %s from %s is %s: %.2f m from the cut place, %s%s", w.name.c_str(), j.from.c_str(), p < 0 ? "gone" : nails.count(w.name) ? ("bolted to " + w.host).c_str() : "loose", p < 0 ? 0 : b ? sqrt(pow(r.pos[0] - w.pos[0], 2) + pow(r.pos[1] - w.pos[1], 2) + pow(r.pos[2] - w.pos[2], 2)) : dist(all[p].at, w.pos), !b ? "no body found" : czHolds(r) ? "held" : r.m.active == 0xFFFFFFFFu ? "asleep" : "awake", all[std::max(p, 0)].at[1] > w.pos[1] + 5 ? ", STILL UP" : ""); } j.taken = true; j.stage = 9; }
        else if (j.stage != 4 && j.stage < 9 && now - j.at > 8000) { ml->Log(MOD, "shear: the pieces of %s took too long (step %d, %s)", j.from.c_str(), j.stage, j.why.c_str()); j.stage = 9; }
        if (j.stage == 9) {      // no pieces came: what was cut through falls as it is
            if (!j.taken && old_ >= 0 && !nails.count(j.from)) { bool falls = false; for (auto& f : falls_) falls |= f.name == j.from; if (!falls) single(j.from, { rnd_() - .5, 0, rnd_() - .5 }, now, false); static DWORD said; if (cutHere && (!said || now - said > 30000)) said = now ? now : 1, ml->Toast(("The cut pieces did not come: " + (j.why.empty() ? std::string("see the log") : j.why)).c_str()); }
            jobs_.erase(jobs_.begin() + k); } else k++;
    }
    ReleaseSRWLockExclusive(&jobLock);
}
static void FallTick(uintptr_t site, int n, DWORD now) {
    static uintptr_t of; if (of != site) { of = site; falls_.clear(); scrap_.clear(); lumps_.clear(); strains_.clear(); strained_.clear(); jobs_.clear(); { std::string l = LongGet(ml, MOD, "strained"); size_t a = 0; while (a < l.size()) { size_t e = l.find(',', a); if (e == std::string::npos) e = l.size(); if (e > a) strained_.insert(l.substr(a, e - a)); a = e + 1; } } std::string l = LongGet(ml, MOD, "scrap"); size_t a = 0; while (a < l.size()) { size_t e = l.find(',', a); if (e == std::string::npos) e = l.size(); if (e > a) scrap_.insert(l.substr(a, e - a)); a = e + 1; } }
    static DWORD kept; static std::string had; if (now - kept > 3000) { kept = now; if (n > 0 && now - siteAt > 6000) for (auto it = scrap_.begin(); it != scrap_.end();) { const int p = byName(n, *it); if (p < 0) it = scrap_.erase(it); else ++it; } std::string l; for (auto& s : scrap_) l += (l.empty() ? "" : ",") + s; if (l != had && (now - siteAt > 6000 || !l.empty())) had = l, LongSet(ml, MOD, "scrap", l); static std::string hadS; if (n > 0 && now - siteAt > 6000) for (auto it = strained_.begin(); it != strained_.end();) if (!nails.count(*it)) it = strained_.erase(it); else ++it; l.clear(); for (auto& s : strained_) l += (l.empty() ? "" : ",") + s; if (l != hadS && (now - siteAt > 6000 || !l.empty())) hadS = l, LongSet(ml, MOD, "strained", l); }
    CutTick(site, n, now); LumpTick(site, n, now); KnockTick(site, n, now);
    for (size_t k = 0; k < falls_.size();) {
        Fall& f = falls_[k]; const int p = byName(n, f.name); if (p < 0 || all[p].moving || nails.count(f.name) || (int)(now - f.at) > 9000) { falls_.erase(falls_.begin() + k); continue; } if ((int)(now - f.at) < 0) { k++; continue; } BodyRef r; const bool b = bodyAny(all[p], &r); if (f.stage > 1) SB_Mine(site, all[p].machine);
        if (f.fresh && f.stage == 2 && b) {      // a new piece may begin inside something that lies there: it is let out gently, not shot away
            if (now - f.at > 700) f.fresh = false; else { float V[3] = { r.m.v[0], r.m.v[1], r.m.v[2] }, W[3] = { r.m.w[0], r.m.w[1], r.m.w[2] }; const double h = hypot(V[0], V[2]), w = hypot(hypot(W[0], W[1]), W[2]); bool cap = false; if (h > 2) V[0] *= (float)(2 / h), V[2] *= (float)(2 / h), cap = true; if (V[1] > 1.5f) V[1] = 1.5f, cap = true; if (w > 3) { for (float& x : W) x *= (float)(3 / w); cap = true; } if (cap) wr(r.motion, V, 12), wr(r.motion + 16, W, 12), r.m.v[1] = V[1]; } }
        if (f.stage < 2) {      // it has to be awake first
            if (rouse(site, all[p], b ? &r : NULL)) { float V[3] = { (float)f.v[0], -0.3f, (float)f.v[2] }, W[3] = { (float)(f.w * 0.4), (float)f.w, (float)(-f.w * 0.3) }; wr(r.motion, V, 12); wr(r.motion + 16, W, 12); f.stage = 2; f.at = now; }
            else if (now - f.at > 3000) { static int no; if (no++ < 20) ml->Log(MOD, "shear: %s does not wake up (%s)", f.name.c_str(), !b ? "its body was not found" : czHolds(r) ? "it is held" : "it sleeps"); f.stage = 2; } }
        else if (b && f.hinge && now - f.at < f.hinge) { const double t = (now - f.at) / 1000.0; rg::V w = rg::mul({ f.ax[0], f.ax[1], f.ax[2] }, 2.6 * t), v = rg::cross(w, { r.pos[0] - f.piv[0], r.pos[1] - f.piv[1], r.pos[2] - f.piv[2] }); const float V[3] = { (float)v[0], (float)v[1], (float)v[2] }, W[3] = { (float)w[0], (float)w[1], (float)w[2] }; wr(r.motion, V, 12); wr(r.motion + 16, W, 12); }
        else if (b && f.pull && now - f.at < f.pull) {      // the foot of a post goes first, its top comes down after it
            double lo[3], hi[3]; sizeOf(all[p].id, lo, hi); const double h = std::max(0.5, (hi[1] - lo[1]) / 2); const bool up = hi[1] - lo[1] > std::max(hi[0] - lo[0], hi[2] - lo[2]); const bool wall = !up && hi[1] - lo[1] > 1.5 && std::min(hi[0] - lo[0], hi[2] - lo[2]) < 0.9;
            if (wall) { float V[3] = { (float)(f.out[0] * 0.5 * h), r.m.v[1], (float)(f.out[1] * 0.5 * h) }, W[3] = { (float)(f.out[1] * 0.65), 0, (float)(-f.out[0] * 0.65) }; wr(r.motion, V, 12); wr(r.motion + 16, W, 12); k++; continue; }      // its top goes out
            float V[3] = { (float)(f.out[0] * (up ? 1.8 : 1.6)), up ? -0.4f : -0.8f, (float)(f.out[1] * (up ? 1.8 : 1.6)) }, W[3] = { (float)(up ? -f.out[1] * 2.2 / h : 0), 0, (float)(up ? f.out[0] * 2.2 / h : 0) }; wr(r.motion, V, 12); wr(r.motion + 16, W, 12); }
        else if (b) { const double v = -r.m.v[1]; if (f.last > 1.6 && v < 0.5 * f.last && !f.hit) { f.hit = true; bendIt(all[p].name, all[p].id, f.last); landSnd(all[p].id, all[p].at, std::min(1.5, 0.3 + f.last * 0.12)); } f.last = std::max(v, 0.0); }
        k++; }
}
static double holdsOut(double kg, bool loose) { return std::max(0.7, std::min(5.0, (0.7 + kg / 900) * (loose ? 0.6 : 1))); }      // seconds in the jaws
static std::string saidOf(const CutResult& R) {      // what the one in the cab reads
    char b[160]; if (R.down > 0 && R.cap > 0 && R.load > R.cap) snprintf(b, sizeof b, "Cut. %.0f t hang on bolts good for %.0f t. Stand clear: %d parts", R.load / 1000, R.cap / 1000, R.down); else if (R.down > 0) snprintf(b, sizeof b, "Cut. Stand clear: %d more come down", R.down);
    else if (R.held > 0 && R.load > R.cap) snprintf(b, sizeof b, "Cut. It sags, and holds: %.0f t on bolts good for %.0f t. One more cut brings it down", R.load / 1000, R.cap / 1000);
    else if (R.held > 0) snprintf(b, sizeof b, "Cut. The other bolts still hold: %.0f t on bolts good for %.0f t", R.load / 1000, R.cap / 1000); else if (R.stay > 0) snprintf(b, sizeof b, R.stay > 1 ? "Cut. Both halves still hang by the bolts at their own ends" : "Cut. One half is still bolted at its end"); else if (R.pieces > 1) snprintf(b, sizeof b, "Cut into %d pieces. A scrap bay (Site gear) buys them", R.pieces); else snprintf(b, sizeof b, "Cut through"); return b;
}
static bool smallest(const char* id) { const CutDef* c = cutOf(id); return c && c->len < 2; }
static void kinkBack(const SBPlaced& p, double* w); static double sagHere(const double* at);      // bend.h: how much lower than it stands the steel is drawn here
static void ShearTick(uintptr_t site, int n, DWORD now) {      // on the game of whoever works the excavator
    static std::string in; static double bitten; static DWORD last; ShearAsk q; AcquireSRWLockShared(&shearLock); q = shearAsk; ReleaseSRWLockShared(&shearLock); if (!q.when || now - q.when > 250) { if (now - last > 1500) in.clear(), bitten = 0; return; }
    int best = -1; double d = 0.42; for (int i = 0; i < n; i++) { if (all[i].moving || !steel(all[i].id) || uncut(all[i].id) || !strcmp(all[i].id, "stl_scrap") || hypot(all[i].at[0] - q.at[0], all[i].at[2] - q.at[2]) > 14) continue; double e = 1e9; const double up_ = nails.count(all[i].name) ? sagHere(q.at) : 0; for (int k = -1; k < 2; k++) { double w[3] = { q.at[0] + 0.3 * k * q.along[0], q.at[1] + 0.3 * k * q.along[1] + up_, q.at[2] + 0.3 * k * q.along[2] }; if (up_ >= 0 && cutOf(all[i].id)) kinkBack(all[i], w); e = std::min(e, hugFar(all[i], w) + 0.05 * abs(k)); } if (!isPanel(all[i].id) && !cutOf(all[i].id)) e += 0.12; if (all[i].name == in) e -= 0.1; if (e < d) d = e, best = i; }
    auto say = [&](int s, const char* t, const char* name, double pay) { AcquireSRWLockExclusive(&shearLock); shearSay.state = s; shearSay.text = t; shearSay.name = name; shearSay.pay = pay; shearSay.when = now; ReleaseSRWLockExclusive(&shearLock); };
    const DWORD dt = std::min<DWORD>(now - last, 100); last = now; if (best < 0) { in.clear(); bitten = 0; say(0, "", "", 0); return; } const SBPlaced P = all[best]; if (in != P.name) in = P.name, bitten = 0; char b[160];
    if (!isPanel(P.id) && !cutOf(P.id)) { say(1, "That is a foundation. The shear cuts steel that is bolted on", "", 0); return; } if (guest_ && (!linked_ || link_.may < 2)) { say(1, linked_ ? "The host has not let you unbolt, so you cannot cut either" : "No link to the host's game", "", 0); return; }
    if (smallest(P.id) && !nails.count(P.name)) { say(1, "Small enough. Hold it in the jaws, or lift it, and haul it to a scrap bay", "", 0); return; } AcquireSRWLockShared(&jobLock); const bool busy = cutting_(P.name); ReleaseSRWLockShared(&jobLock); if (busy) return;
    const bool on = nails.count(P.name) != 0; const double kg = kgOf(P), need = holdsOut(kg, !on); const double b_ = bitten; bitten += dt / 1000.0; for (double s_ : { .3, .55, .8 }) if (b_ < s_ * need && bitten >= s_ * need && need > 1) Snd(s_ == .55 ? "groan" : "bolt", q.at, s_ == .55 ? .7 : .35, 0);      // it gives, a little at a time
    const char* t = P.id; for (auto& w : TITLES) if (!strcmp(w.id, P.id)) t = w.name; if (const CutDef* c = cutOf(P.id)) t = c->kind == 'c' || c->kind == 'h' ? "a cut column" : c->kind == 'b' ? "a cut beam" : c->kind == 'g' ? "a cut girder" : c->kind == 't' ? "a steel tangle" : "a bent sheet"; SndOn("shear", "bite", q.at, 1);
    if (bitten < need) { snprintf(b, sizeof b, "%s %.60s: %.0f %%", on ? "Cutting" : "Cutting up", t, 100 * bitten / need); say(1, b, "", 0); return; } bitten = -0.8; in.clear();
    if (on) q.at[1] += sagHere(q.at); if (on && cutOf(P.id)) kinkBack(P, q.at);      // bitten where one sees it
    if (guest_) { char a[160]; snprintf(a, sizeof a, "#cut %s %.2f %.2f %.2f", P.name, q.at[0], q.at[1], q.at[2]); link_.Ask(a); say(2, "Cut through", P.name, 0); return; }
    if (!on && !cutHere) { scrap_.erase(P.name); const double pay = floor(kg * 0.12); snprintf(b, sizeof b, "%.1f t of scrap, $%.0f", kg / 1000, pay); Snd("snap", q.at, 0.8, 0); ml->Log(MOD, "shear: %s cut up, %.0f kg", P.name, kg); say(3, b, P.name, pay); return; }      // a game build that cannot be asked for new pieces: taken away and paid at once
    double bite[3]; hugFar(P, q.at, bite); const CutResult R = CutThrough(site, n, P.name, now, "you", bite); say(2, saidOf(R).c_str(), P.name, 0);
}
static bool CutAsk(uintptr_t site, int n, const Peer& who, const std::string& s, bool may, DWORD now) {      // at the host's: a guest cut something
    if (s.compare(0, 5, "#cut ")) return false; char name[96]; double at[3]; if (sscanf(s.c_str() + 5, "%95s %lf %lf %lf", name, at, at + 1, at + 2) != 4) return true; if (!may) { link_.Tell(who.id, "The host has not let you unbolt, so you cannot cut either"); return true; }
    const int i = byName(n, name); double bite[3]; if (i < 0 || all[i].moving || cutting_(name) || (smallest(all[i].id) && !nails.count(name)) || (!isPanel(all[i].id) && !cutOf(all[i].id)) || hugFar(all[i], at, bite) > 2.5) return true; char w[24]; snprintf(w, sizeof w, "player %d", who.no); link_.Tell(who.id, saidOf(CutThrough(site, n, name, now, w, bite))); return true;
}
