// The scrap magnet. The tool's script says where its face is and whether it is live (code/stl_magnet_step.luau). Loose steel under it is pulled up, sticks where it touches and goes
// along with the disc, till the magnet is switched off. The disc weighs what hangs on it for as long, so the excavator feels it. It runs on the game of whoever works the excavator
struct MagAsk { rg::V at, down; bool live; DWORD when; };
struct MagHeld { std::string name; double kg; rg::V rel; rg::Q rq; double gap; int lost = 0; };      // rel, rq: its middle from the face, and how it is turned, both in the disc's own axes; gap: how far it still is from the steel
struct MagTool { MagAsk a{}; bool live = false, has = false; uintptr_t body = 0; rg::V off{}, n0{}; float perKg = 0, inv[3] = { 0, 0, 0 }; double times = 1; DWORD tried = 0; std::vector<MagHeld> h; std::map<std::string, int> near_; std::map<std::string, DWORD> let; rg::V was{}, wasN{}; DWORD last = 0; std::string text; };
static std::vector<MagTool> mags_; static std::vector<MagAsk> magAsks_; static std::vector<std::pair<rg::V, std::string>> magSays_; static SRWLOCK magLock = SRWLOCK_INIT;
static const double MAG_KG = 1487, MAG_R = .74, MAG_REACH = 1.15, MAG_MOST = 5000, MAG_ARM = 1500;      // the disc's own weight and radius; how far it reaches, m; what it carries, kg; and how far out the weight may hang, kg m
extern "C" __declspec(dllexport) int STL_MagnetV1(const double at[3], const double down[3], int live, char* text, int n) {
    MagAsk q; for (int k = 0; k < 3; k++) q.at[k] = at[k], q.down[k] = down[k]; q.live = live != 0; const DWORD now = GetTickCount(); q.when = now ? now : 1; if (text && n > 0) text[0] = 0; int held = 0;
    AcquireSRWLockExclusive(&magLock); bool had = false; for (auto& a : magAsks_) if (rg::len(rg::add(a.at, q.at, -1)) < 1.5) { a = q; had = true; break; } if (!had && magAsks_.size() < 16) magAsks_.push_back(q);
    for (auto& s : magSays_) if (rg::len(rg::add(s.first, q.at, -1)) < 1.5) { if (text && n > 0) snprintf(text, n, "%s", s.second.c_str()); held = 1; break; } ReleaseSRWLockExclusive(&magLock); return held;
}
// the piece as it lies: its body's middle and turn, and the point of it that is nearest to this one
static double nearOn(const SBPlaced& p, const BodyRef& R, const rg::V& w, rg::V* q) {
    const TagDef* T = tagOf(p.id); const Shape* S = shapeOf(p.id); if (!T || !S) return 1e9; const rg::Q t = { R.q[0], R.q[1], R.q[2], R.q[3] }; const rg::V X = { R.pos[0], R.pos[1], R.pos[2] }, o = rg::add(rg::turn(rg::conj(t), rg::add(w, X, -1)), { T->mid[0], T->mid[1], T->mid[2] }); double best = 1e9; rg::V b_{};
    for (int k = 0; k < S->n; k++) { const HugBox& b = HUGS[S->first + k]; rg::V c; double d = 0; for (int a = 0; a < 3; a++) { c[a] = std::max((double)b.lo[a], std::min((double)b.hi[a], o[a])); d += (c[a] - o[a]) * (c[a] - o[a]); } if (d < best) best = d, b_ = c; }
    if (q) *q = rg::add(X, rg::turn(t, rg::add(b_, { T->mid[0], T->mid[1], T->mid[2] }, -1))); return sqrt(best);
}
static void magHeft(MagTool& M, double times) {
    if (!M.has || fabs(times / M.times - 1) < .01) return; BodyRef r; if (!readBody(M.body, finder.posBytes, finder.motionAt, &r) || !readMotion(&r) || fabs(r.m.perKg * M.times / M.perKg - 1) > 2e-3) { M.has = false; M.times = 1; return; }
    const float m = (float)(M.perKg / times), I[3] = { (float)(M.inv[0] / times), (float)(M.inv[1] / times), (float)(M.inv[2] / times) }; if (wr(r.motion + offsetof(Motion, inv), I, 12) && wr(r.motion + offsetof(Motion, perKg), &m, 4)) M.times = times;
}
static void magLetGo(MagTool& M, size_t k, int n, DWORD now) {
    const std::string name = M.h[k].name; M.h.erase(M.h.begin() + k); M.let[name] = now; const int i = byName(n, name); BodyRef r; if (i < 0) return; if (bodyAny(all[i], &r)) rests(r.motion, true);
    Fall f; f.name = name; f.at = now; f.stage = 2; f.v[0] = f.v[1] = f.v[2] = f.w = 0; f.last = 0; f.hit = false; f.out[0] = f.out[1] = 0; f.pull = 0; falls_.push_back(f);      // it is heard, and bends, when it lands
}
static bool magFind(MagTool& M, DWORD now) {      // the disc's own body: the one of its weight at that place
    BodyRef r; if (M.has) { if (readBody(M.body, finder.posBytes, finder.motionAt, &r) && readMotion(&r) && fabs(r.m.perKg * M.times / M.perKg - 1) < 2e-3 && hypot(hypot(r.pos[0] - M.a.at[0], r.pos[2] - M.a.at[2]), r.pos[1] - M.a.at[1]) < 2.5) return true; M.has = false; M.times = 1; }
    if (M.tried && now - M.tried < 700) return false; M.tried = now ? now : 1; if (!listNow()) return false; std::vector<uintptr_t> P(finder.n); if (!rd(finder.list, P.data(), P.size() * 8)) return false; double best = 1.3;
    for (uintptr_t q : P) { if (!q || (q & 1) || !readBody(q, finder.posBytes, finder.motionAt, &r)) continue; const double d = hypot(hypot(r.pos[0] - M.a.at[0], r.pos[2] - M.a.at[2]), r.pos[1] - M.a.at[1]); if (d >= best || !readMotion(&r) || fabs(r.m.perKg * MAG_KG - 1) > 3e-3) continue;
        best = d; M.body = q; M.perKg = r.m.perKg; memcpy(M.inv, r.m.inv, 12); M.times = 1; M.has = true; const rg::Q t = { r.q[0], r.q[1], r.q[2], r.q[3] }; M.off = rg::turn(rg::conj(t), rg::add(M.a.at, { r.pos[0], r.pos[1], r.pos[2] }, -1)); M.n0 = rg::turn(rg::conj(t), M.a.down); }
    static bool said; if (!said) { said = true; ml->Log(MOD, "magnet: %s", M.has ? "its disc was found, it weighs what hangs on it" : "its disc was not found among the bodies: it works, but weighs nothing more"); } return M.has;
}
static void MagnetTick(uintptr_t site, int n, DWORD now) {
    static uintptr_t of; if (of != site) { of = site; mags_.clear(); AcquireSRWLockExclusive(&magLock); magAsks_.clear(); magSays_.clear(); ReleaseSRWLockExclusive(&magLock); }
    std::vector<MagAsk> Q; AcquireSRWLockExclusive(&magLock); magAsks_.erase(std::remove_if(magAsks_.begin(), magAsks_.end(), [&](const MagAsk& a) { return now - a.when > 400; }), magAsks_.end()); Q = magAsks_; ReleaseSRWLockExclusive(&magLock); if (Q.empty() && mags_.empty()) return;
    std::vector<char> met(mags_.size(), 0); for (auto& q : Q) { MagTool* M = 0; for (size_t k = 0; k < mags_.size(); k++) if (!met[k] && rg::len(rg::add(mags_[k].a.at, q.at, -1)) < 2.5) { M = &mags_[k]; met[k] = 1; break; } if (!M) { if (!q.live) continue; mags_.push_back(MagTool()); met.push_back(1); M = &mags_.back(); M->was = q.at; M->wasN = q.down; } M->a = q; }
    std::vector<std::pair<rg::V, std::string>> says; const double dt = 1 / 60.0, g = 9.81 / 60;
    for (size_t m = 0; m < mags_.size();) {
        MagTool& M = mags_[m]; const bool live = met[m] && M.a.live;
        if (!live) { if (M.live) { Snd("unbolt", M.a.at.data(), .6, 0); ml->Log(MOD, "magnet: off, %zu pieces let go", M.h.size()); } while (!M.h.empty()) magLetGo(M, M.h.size() - 1, n, now); magHeft(M, 1); M.live = false; if (!met[m]) { mags_.erase(mags_.begin() + m); met.erase(met.begin() + m); continue; } M.near_.clear(); M.was = M.a.at; M.wasN = M.a.down; m++; continue; }
        if (!M.live) { M.live = true; Snd("clang", M.a.at.data(), .35, 0); }
        SndOn("magnet", "hum", M.a.at.data(), .5 + .1 * std::min<size_t>(4, M.h.size()));
        // where the face is, and how it moves: by the disc's own body, or else by what the script said last time
        rg::V F = M.a.at, N = M.a.down, X = F, V{}, W{}; rg::Q R = { 0, 0, 0, 1 }; BodyRef r;
        if (magFind(M, now) && readBody(M.body, finder.posBytes, finder.motionAt, &r) && readMotion(&r)) {
            R = { r.q[0], r.q[1], r.q[2], r.q[3] }; X = { r.pos[0], r.pos[1], r.pos[2] }; V = { r.m.v[0], r.m.v[1], r.m.v[2] }; W = { r.m.w[0], r.m.w[1], r.m.w[2] }; if (rg::len(V) < .15 && rg::len(W) < .1) { const rg::V o = rg::turn(rg::conj(R), rg::add(M.a.at, X, -1)), d = rg::turn(rg::conj(R), M.a.down); for (int k = 0; k < 3; k++) M.off[k] += .05 * (o[k] - M.off[k]), M.n0[k] += .05 * (d[k] - M.n0[k]); } F = rg::add(X, rg::turn(R, M.off)); N = rg::turn(R, M.n0); }
        else { const rg::V d = rg::add(M.a.at, M.was, -1); V = rg::mul(d, 1 / dt); if (rg::len(V) > 12) V = { 0, 0, 0 }; const rg::V a = { 0, -1, 0 }, c = rg::cross(a, N); R = rg::norm({ c[0], c[1], c[2], 1 + rg::dot(a, N) + 1e-9 }); }
        M.was = M.a.at; M.wasN = M.a.down; { const double l = rg::len(N); if (l > .5) N = rg::mul(N, 1 / l); }
        auto speedAt = [&](const rg::V& p) { return rg::add(V, rg::cross(W, rg::add(p, X, -1))); }; double load = 0; for (auto& q : M.h) load += q.kg; const char* why = 0;
        // what it holds
        for (size_t k = 0; k < M.h.size();) {
            MagHeld& q = M.h[k]; const int i = byName(n, q.name); BodyRef b; if (i < 0 || all[i].moving || nails.count(q.name)) { M.h.erase(M.h.begin() + k); continue; } SB_Mine(site, all[i].machine); if (!bodyAny(all[i], &b)) { if (++q.lost > 60) { magLetGo(M, k, n, now); continue; } k++; continue; }
            if (!awake_(b)) { rouse(site, all[i], &b); k++; continue; } rests(b.motion, false); if (q.gap > .012) { const double s = std::min(.006, q.gap - .012); q.gap -= s; q.rel = rg::add(q.rel, rg::turn(rg::conj(R), N), -s); }
            const rg::V to = rg::add(F, rg::turn(R, q.rel)), e = rg::add(to, { b.pos[0], b.pos[1], b.pos[2] }, -1), s = rg::vecOf(rg::qmul(rg::qmul(R, q.rq), rg::conj({ b.q[0], b.q[1], b.q[2], b.q[3] }))); const double off_ = rg::len(e);
            if (off_ > .5 && ++q.lost > 12) { ml->Log(MOD, "magnet: %s was knocked off", q.name.c_str()); magLetGo(M, k, n, now); continue; } if (off_ < .3) q.lost = 0; auto cap = [](rg::V v, double m_) { const double l = rg::len(v); return l > m_ ? rg::mul(v, m_ / l) : v; };
            const rg::V v = rg::add(speedAt(to), cap(rg::mul(e, 18), 3)), w = rg::add(W, cap(rg::mul(s, 14), 3)); const float A[3] = { (float)v[0], (float)(v[1] + g), (float)v[2] }, B[3] = { (float)w[0], (float)w[1], (float)w[2] }; wr(b.motion, A, 12); wr(b.motion + 16, B, 12); k++; }
        // what it pulls at
        rg::V u = rg::cross(N, { 0, 0, 1 }); if (rg::len(u) < .1) u = rg::cross(N, { 1, 0, 0 }); u = rg::mul(u, 1 / rg::len(u)); const rg::V t = rg::cross(N, u); int others = 0;
        for (int i = 0; i < n; i++) {
            const SBPlaced& p = all[i]; if (p.moving || hypot(hypot(p.at[0] - F[0], p.at[2] - F[2]), p.at[1] - F[1]) > 9 || (!isPanel(p.id) && !cutOf(p.id)) || !steel(p.id) || !strcmp(p.id, "stl_scrap") || inHoist.count(p.name)) continue; bool had = false; for (auto& q : M.h) had |= q.name == p.name; if (had) continue;
            const TagDef* T = tagOf(p.id); if (!T) continue; auto l = M.let.find(p.name); if (l != M.let.end()) { if (now - l->second < 1200) continue; M.let.erase(l); } const bool on = nails.count(p.name) != 0; BodyRef b; if (!bodyAny(p, &b)) continue;
            double d = 1e9; rg::V at{}, from{}; for (int k = 0; k < 7; k++) { const double a = k * 1.0471975512, rr = k ? .62 * MAG_R : 0; const rg::V s = rg::add(rg::add(F, u, rr * cos(a)), t, rr * sin(a)); rg::V q; const double e = nearOn(p, b, s, &q); if (e < d && rg::dot(N, rg::add(q, F, -1)) > -.12) d = e, at = q, from = s; } if (d > MAG_REACH) { M.near_.erase(p.name); continue; }
            if (on) { if (d < .12) why = "That is bolted on. Cut it, or take its bolts out"; continue; } if (!myOwn(site, p.machine)) { others++; continue; } const rg::V C = { b.pos[0], b.pos[1], b.pos[2] }, c = rg::add(C, F, -1); const double side = rg::len(rg::add(c, N, -rg::dot(c, N)));
            if (T->kg > 3200) { if (d < .35) { static char h_[80]; snprintf(h_, sizeof h_, "That is %.1f t, too much for it. Cut it up first", T->kg / 1000); why = h_; } continue; } if (load + T->kg > MAG_MOST) { why = "It holds no more"; continue; } if (T->kg * std::max(0.0, side - MAG_R) > MAG_ARM) { why = "Take it nearer its middle"; continue; }
            if (!awake_(b)) { rouse(site, p, &b); continue; } SB_Mine(site, p.machine); rests(b.motion, false); rouse_.erase(p.name);
            rg::V v = { b.m.v[0], b.m.v[1], b.m.v[2] }, w = { b.m.w[0], b.m.w[1], b.m.w[2] }; const rg::V arm = rg::add(at, C, -1), rel = rg::add(rg::add(v, rg::cross(w, arm)), speedAt(at), -1); int& k = M.near_[p.name];
            if (rg::len(rel) < .6 && (d < .07 || (d < .5 && !M.h.empty()) || k > 45)) k++; else if (d >= .5) k = 0; else if (k > 0) k--;
            if (k > (d < .07 ? 4 : 50) && d < .5) { MagHeld q; q.name = p.name; q.kg = T->kg; q.rel = rg::turn(rg::conj(R), c); q.rq = rg::qmul(rg::conj(R), { b.q[0], b.q[1], b.q[2], b.q[3] }); q.gap = d < .07 ? d : 0; M.h.push_back(q); load += q.kg; M.near_.erase(p.name); for (size_t f = 0; f < falls_.size();) if (falls_[f].name == p.name) falls_.erase(falls_.begin() + f); else f++; Snd("clang", at.data(), std::min(.9, .3 + T->kg / 1500), 0); continue; }
            rg::V dir = rg::add(from, at, -1); const double dl = rg::len(dir); dir = dl > .02 ? rg::mul(dir, 1 / dl) : rg::mul(N, -1); const double near01 = 1 - d / MAG_REACH, A = 15 + 34 * near01 * near01, most = .7 + 2.2 * d; double push = A * dt; const double go = rg::dot(rel, dir); if (go > most) push = 0; else push = std::min(push, most - go);
            // the pull goes to the point that is nearest: the piece swings that side up first, as a real one does
            const double L2 = [&] { double lo[3], hi[3], e = 0; sizeOf(p.id, lo, hi); for (int j = 0; j < 3; j++) e += (hi[j] - lo[j]) * (hi[j] - lo[j]); return std::max(.08, e / 12); }(); v = rg::add(v, dir, push * .8); v[1] += g * .5 * near01; w = rg::add(w, rg::cross(arm, dir), std::min(push, .35) * .8 / (L2 + rg::dot(arm, arm) * .25)); v = rg::add(v, rg::add(rel, dir, -go), -.05); w = rg::mul(w, .95); if (rg::len(w) > 3) w = rg::mul(w, 3 / rg::len(w));
            const float A_[3] = { (float)v[0], (float)v[1], (float)v[2] }, B_[3] = { (float)w[0], (float)w[1], (float)w[2] }; wr(b.motion, A_, 12); wr(b.motion + 16, B_, 12); }
        magHeft(M, (MAG_KG + load) / MAG_KG); char b[120]; if (why && load < 1) snprintf(b, sizeof b, "%s", why); else if (why) snprintf(b, sizeof b, "Magnet: %.1f t. %s", load / 1000, why); else if (M.h.empty()) snprintf(b, sizeof b, others ? "The host's game moves this steel: let the host work the magnet" : "Magnet on"); else snprintf(b, sizeof b, "Magnet: %zu piece%s, %.1f t", M.h.size(), M.h.size() == 1 ? "" : "s", load / 1000); says.push_back({ M.a.at, b }); m++; }
    AcquireSRWLockExclusive(&magLock); magSays_.swap(says); ReleaseSRWLockExclusive(&magLock);
}
static bool onMagnet(const char* name) { for (auto& M : mags_) for (auto& q : M.h) if (q.name == name) return true; return false; }
