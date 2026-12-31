// The game's camera, found by how it behaves. The loader's camera event says where the game keeps it; round there (and round the site, where older
// builds have it) every place that could be an eye is tried with every number beside it that could be the way it looks: a vector, a column of a
// matrix, or two angles. Over the shoulder the right pair gives itself away: when you stand still and turn, the eye goes round you and the look
// stays on you and turns by just as much. The camera is only read, never written.
#pragma once
struct CamSrc { uintptr_t eye, dir, fov; int kind, conv; double turned, err, walk, pe[3], pd[3], pl[3]; bool has, strict; };      // kind: 0 three floats, 1 a matrix column, 2 three doubles, 3 yaw then pitch, 4 pitch then yaw, 5 only the eye: it looks at you
static volatile uintptr_t camHint;
static void OnCamera(uintptr_t c) { camHint = c; }
static bool rd(uintptr_t at, void* o, size_t n) { SIZE_T g = 0; return at > 0x10000 && ReadProcessMemory(GetCurrentProcess(), (const void*)at, o, n, &g) && g == n; }
// writes into the game we run in: only where memory is there and may be written
static bool putHere(uintptr_t at, const void* v, size_t n) {
    MEMORY_BASIC_INFORMATION mb; if (at <= 0x10000 || !VirtualQuery((void*)at, &mb, sizeof mb) || mb.State != MEM_COMMIT || (mb.Protect & PAGE_GUARD) || !(mb.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) || at + n > (uintptr_t)mb.BaseAddress + mb.RegionSize) return false;
    memcpy((void*)at, v, n); return true;
}
static bool unit3(double* d) { const double l = d[0] * d[0] + d[1] * d[1] + d[2] * d[2]; if (!(l > 0.985 && l < 1.015)) return false; const double k = 1 / sqrt(l); for (int i = 0; i < 3; i++) d[i] *= k; return true; }
static double dot3(const double* a, const double* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static double gap3(const double* a, const double* b) { return sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
static void angles(double yaw, double pitch, int conv, double* d) {           // conv: 1, 2, 4 turn x, y, z round, 8 yaw counts from x
    const double c = cos(pitch), a = sin(yaw) * c, b = cos(yaw) * c; d[0] = (conv & 1 ? -1 : 1) * (conv & 8 ? b : a); d[1] = (conv & 2 ? -1 : 1) * sin(pitch); d[2] = (conv & 4 ? -1 : 1) * (conv & 8 ? a : b); }
static bool eyeOf(const double* e) { for (int i = 0; i < 3; i++) if (!(fabs(e[i]) < 1e5)) return false; return fabs(e[0]) + fabs(e[2]) > 1e-3; }
static bool camSee(const CamSrc& s, const double* head, double* eye, double* dir) {
    if (!rd(s.eye, eye, 24) || !eyeOf(eye)) return false;
    if (s.kind == 0) { float f[3]; if (!rd(s.dir, f, 12)) return false; for (int i = 0; i < 3; i++) dir[i] = s.conv ? -f[i] : f[i]; return unit3(dir); }
    if (s.kind == 1) { float f[9]; if (!rd(s.dir, f, 36)) return false; for (int i = 0; i < 3; i++) dir[i] = s.conv ? -f[4 * i] : f[4 * i]; return unit3(dir); }
    if (s.kind == 2) { if (!rd(s.dir, dir, 24)) return false; if (s.conv) for (int i = 0; i < 3; i++) dir[i] = -dir[i]; return unit3(dir); }
    if (s.kind < 5) { float f[2]; if (!rd(s.dir, f, 8) || !(fabs(f[0]) < 100) || !(fabs(f[1]) < 100)) return false; angles(f[s.kind == 4], f[s.kind == 3], s.conv, dir); return true; }
    const double l = gap3(head, eye); if (l < 1.2) return false; for (int i = 0; i < 3; i++) dir[i] = (head[i] - eye[i]) / l; return true;
}
static float camFov(const CamSrc& s) { float f = 0; if (s.fov && rd(s.fov, &f, 4)) { if (f > 0.35f && f < 2.1f) f *= 57.29578f; if (f >= 20 && f <= 120) return f; } return 55; }
// everything in this stretch of memory that could be it now. strict: the way the Mod Loader knows it, taken at once
static void camSeek(uintptr_t from, size_t len, const double* me, const double* head, std::vector<CamSrc>& out) {
    static const size_t PAGE = 0x1000; static std::vector<uint8_t> m; from &= ~(uintptr_t)(PAGE - 1); len = (len + 2 * PAGE - 1) & ~(PAGE - 1); m.assign(len, 0);
    for (size_t p = 0; p < len; p += PAGE) if (!rd(from + p, &m[p], PAGE)) memset(&m[p], 0, PAGE);
    auto F = [&](size_t p) { float f; memcpy(&f, &m[p], 4); return f; }; int eyes = 0;
    for (size_t p = 0; p + 40 < len && eyes < 400 && out.size() < 1200; p += 8) {
        double e[3]; memcpy(e, &m[p], 24); if (!eyeOf(e) || !(hypot(e[0] - me[0], e[2] - me[2]) < 60) || !(fabs(e[1] - me[1]) < 50)) continue;
        CamSrc s; memset(&s, 0, sizeof s); s.eye = from + p; const size_t a = p > 0x200 ? p - 0x200 : 0, z = std::min(len - 40, p + 0x200);
        size_t bf = 0; for (size_t q = a & ~(size_t)3; q < z; q += 4) { const float f = F(q); if (((f >= 54 && f <= 56) || (f > 0.942f && f < 0.978f)) && (!bf || llabs((long long)q - (long long)p) < llabs((long long)bf - (long long)p))) bf = q; } if (bf) s.fov = from + bf;
        if (p >= 0x68 && p + 0x30 < len) { double z2, d[3] = { F(p + 0x20), F(p + 0x24), F(p + 0x28) }; memcpy(&z2, &m[p + 24], 8); const float nr = F(p - 0x68), fv = F(p - 0x64); if (fabs(z2 - e[2]) < 2 && nr > 0.01f && nr < 5 && fv > 10 && fv < 150 && unit3(d)) { CamSrc t = s; t.strict = true; t.dir = s.eye + 0x20; t.fov = s.eye - 0x64; out.push_back(t); } }
        const double l = gap3(e, head); if (l < 1.8 || l > 14) continue; eyes++; double L[3]; for (int i = 0; i < 3; i++) L[i] = (head[i] - e[i]) / l;
        s.kind = 5; out.push_back(s);
        for (size_t q = a & ~(size_t)3; q < z; q += 4) {
            const double f[3] = { F(q), F(q + 4), F(q + 8) }; double d[3] = { f[0], f[1], f[2] }; s.dir = from + q;
            if (fabs(f[0]) <= 1.01 && fabs(f[1]) <= 1.01 && fabs(f[2]) <= 1.01 && unit3(d) && fabs(dot3(d, L)) > 0.95) { s.kind = 0; s.conv = dot3(d, L) < 0; out.push_back(s); }
            if (q + 36 < len) { double g[3] = { f[0], F(q + 16), F(q + 32) }; if (fabs(g[0]) <= 1.01 && fabs(g[1]) <= 1.01 && fabs(g[2]) <= 1.01 && unit3(g) && fabs(dot3(g, L)) > 0.95) { s.kind = 1; s.conv = dot3(g, L) < 0; out.push_back(s); } }
            if (!(q & 7) && q + 24 < len) { double g[3]; memcpy(g, &m[q], 24); if (fabs(g[0]) <= 1.01 && fabs(g[1]) <= 1.01 && fabs(g[2]) <= 1.01 && unit3(g) && fabs(dot3(g, L)) > 0.95) { s.kind = 2; s.conv = dot3(g, L) < 0; out.push_back(s); } }
            if (fabs(f[0]) < 13 && fabs(f[1]) < 13 && (fabs(f[0]) > 1e-4 || fabs(f[1]) > 1e-4)) for (int k = 3; k < 5; k++) { const double yaw = f[k == 4], pitch = f[k == 3]; if (fabs(pitch) > 1.6) continue; for (int c = 0; c < 16; c++) { angles(yaw, pitch, c, d); if (dot3(d, L) > 0.95) { s.kind = k; s.conv = c; out.push_back(s); } } }
        }
    }
}
// each tick: which of them behaves as the camera does. me: the middle of your figure
struct CamFinder {                                             // one for the tick, one for the picture: the game uses some of these places for other things in between
    const char* what; std::vector<std::pair<uintptr_t, int>> not_; double off_; int good_ = 0, quick_ = 0;      // good_: ticks it has behaved; after five seconds of them it is never given up for a moment of something else, as when you climb out of a truck
    std::vector<CamSrc> all_; CamSrc is; bool known; double last[3]; uintptr_t site, hint; DWORD sought, began, lost; unsigned tick; bool told, dumped;
    CamFinder(const char* w = "camera") { what = w; off_ = 0; known = false; site = hint = 0; sought = began = lost = 0; tick = 0; told = dumped = false; }
    bool Tick(uintptr_t st, const double* me, bool own, bool foot, double* eye, double* dir, DWORD now) {      // own: the view is the game's now, not CZ Site Build's
        if (st != site) { site = st; hint = camHint; all_.clear(); known = false; sought = now - 10000; began = now; tick = 0; memcpy(last, me, sizeof last); }
        if (!hint && camHint && !known) { all_.clear(); sought = now - 10000; } hint = camHint;
        const double head[3] = { me[0], me[1] + 0.75, me[2] };         if (known) {
            const double mv[2] = { me[0] - last[0], me[2] - last[2] }; memcpy(last, me, sizeof last); bool ok = camSee(is, head, eye, dir) && hypot(eye[0] - me[0], eye[2] - me[2]) < 60 && fabs(eye[1] - me[1]) < 50;
            if (ok && own && foot) {                           // it must go on behaving: over your shoulder it looks at you, and you mostly walk the way it looks
                const double l = gap3(head, eye); const bool fits = l < 1.2 || (l < 16 && ((head[0] - eye[0]) * dir[0] + (head[1] - eye[1]) * dir[1] + (head[2] - eye[2]) * dir[2]) / l > 0.85);
                off_ = fits ? std::max(0.0, off_ - 0.2) : off_ + 1; ok = fits; if (fits && l >= 1.2 && good_ < 300) good_++; if (hypot(mv[0], mv[1]) < 1) is.walk = std::min(5.0, is.walk + mv[0] * dir[0] + mv[1] * dir[2]);
                if (good_ >= 300) off_ = std::min(off_, 5.0), is.walk = std::max(is.walk, 0.0);
                if (off_ > 40 || is.walk < -8) { ml->Log(MOD, "%s: site%+lld does not go on as a camera does (%s), looking again", what, (long long)(is.eye - site), off_ > 40 ? "place" : "way round"); not_.push_back({ is.eye, is.walk < -8 ? is.conv : -1 }); off_ = 0; known = false; all_.clear(); began = now; sought = now - 10000; return false; }
            }
            if (ok) { lost = now; return true; }
            if (own && now - lost > (good_ >= 300 ? 60000u : 8000u)) { known = false; good_ = 0; all_.clear(); began = now; ml->Log(MOD, "camera: lost, looking again"); }
            return false;
        }
        // on this build it has stood in one place in every log so far. Seen there behaving for half a second, it is taken without a search
        if (own && foot && ml->game_id && !strcmp(ml->game_id, "8bc760ee0dcf")) {
            CamSrc s; memset(&s, 0, sizeof s); s.eye = st + 220352; s.dir = s.eye + 32; s.fov = s.eye + 40; s.kind = 3; s.conv = 4; double e[3], d[3]; bool fits = camSee(s, head, e, d); const double l = fits ? gap3(head, e) : 0;
            fits = fits && l > 1.2 && l < 16 && ((head[0] - e[0]) * d[0] + (head[1] - e[1]) * d[1] + (head[2] - e[2]) * d[2]) / l > 0.9; quick_ = fits ? quick_ + 1 : 0;
            if (quick_ >= 30) { quick_ = 0; is = s; known = true; lost = now; good_ = 300; off_ = 0; all_.clear(); memcpy(last, me, sizeof last); ml->Log(MOD, "%s found: where this build keeps it, site+220352", what); return camSee(is, head, eye, dir); } }
        if (!own || tick++ % 3) return false;                  // while it looks: every third tick, to stay light
        const bool still = gap3(me, last) < 0.004; const double mv[2] = { me[0] - last[0], me[2] - last[2] }; memcpy(last, me, sizeof last);
        if (all_.empty() || now - sought > 6000) {
            // those that have begun to prove themselves stay
            std::vector<CamSrc> keep; for (auto& s : all_) if (s.turned > 0.05 && s.err < 0.5 * s.turned) keep.push_back(s);
            if (keep.empty() && now - sought > 1000) {
                sought = now; all_.clear(); if (hint) camSeek(hint - 0x800, 0x2800, me, head, all_); const size_t near_ = all_.size(); camSeek(st - 0x40000, 0x80000, me, head, all_);
                static int said; if (said < 3) { said++; ml->Log(MOD, "camera: %s, %d places to try there, %d round the site", hint ? "the game's place is known" : "no camera event", (int)near_, (int)(all_.size() - near_)); }
            } else if (!keep.empty()) all_.swap(keep), sought = now;
        }
        const CamSrc* best = NULL;
        for (auto& s : all_) {
            double e[3], d[3]; if (!camSee(s, head, e, d)) { s.err += 1; continue; } bool no = false; for (auto& q : not_) no |= q.first == s.eye && (q.second < 0 || q.second == s.conv); if (no) continue; if (hypot(mv[0], mv[1]) < 1) s.walk += mv[0] * d[0] + mv[1] * d[2]; double L[3], l = gap3(head, e); if (s.strict && (l < 1.2 || (l < 14 && ((head[0] - e[0]) * d[0] + (head[1] - e[1]) * d[1] + (head[2] - e[2]) * d[2]) / l > 0.9))) { best = &s; break; } if (l < 1.2) { s.err += 0.1; continue; } for (int i = 0; i < 3; i++) L[i] = (head[i] - e[i]) / l;
            if (s.has && still) { const double t = gap3(L, s.pl); if (t > 0.0008) { double a[3], b[3]; for (int i = 0; i < 3; i++) a[i] = L[i] - s.pl[i], b[i] = d[i] - s.pd[i]; s.turned += t; s.err += s.kind == 5 ? fabs(l - gap3(head, s.pe)) / l : gap3(a, b); } else if (gap3(d, s.pd) > 0.004) s.err += gap3(d, s.pd); }
            memcpy(s.pe, e, sizeof e); memcpy(s.pd, d, sizeof d); memcpy(s.pl, L, sizeof L); s.has = true;
            if (s.kind != 5 && dot3(d, L) < 0.90) s.err += 0.2;
            if (s.turned > (s.kind == 5 ? 0.9 : 0.3) && s.err < 0.2 * s.turned && (!best || rank(s, head) < rank(*best, head))) best = &s;
        }
        if (best && !best->strict && best->turned < 0.6) best = NULL;      // a little longer, so that all that are right have shown it
        if (best) {
            std::vector<const CamSrc*> top; for (auto& s : all_) if (s.turned > 0.3 && s.err < 0.2 * s.turned && s.kind != 5) top.push_back(&s);
            std::sort(top.begin(), top.end(), [&](const CamSrc* a, const CamSrc* b) { return rank(*a, head) < rank(*b, head); });
            for (size_t k = 0; k < top.size() && k < 5; k++) ml->Log(MOD, "%s: could be eye site%+lld, look %+lld kind %d way %d, strays %.3f; up %.2f, to you %.2f degrees", what, (long long)(top[k]->eye - st), (long long)(top[k]->dir - top[k]->eye), top[k]->kind, top[k]->conv, top[k]->err / top[k]->turned, asin(top[k]->pd[1]) * 57.29578, asin(top[k]->pl[1]) * 57.29578);
            is = *best; known = true; lost = now; good_ = 0;
            // on this build the eye of the picture itself is known: measured on players' own pictures it is right to a hand's breadth, where others that turn
            // just as truly lie 0.4 m under it. Taken only when it is there and all but the same place
            if (ml->game_id && !strcmp(ml->game_id, "8bc760ee0dcf")) { const uintptr_t w = st + 220352; double a[3], b[3]; const bool there = rd(w, a, 24) && eyeOf(a) && rd(is.eye, b, 24); const double flat_ = there ? hypot(a[0] - b[0], a[2] - b[2]) : 99, up = there ? a[1] - b[1] : 99;
                ml->Log(MOD, "%s: the picture's own eye is %.2f m beside and %.2f m above the one found%s", what, flat_, up, w == is.eye ? ", the same place" : ""); if (flat_ < 0.4 && fabs(up) < 1) is.eye = w; }
            all_.clear(); static const char* const K[6] = { "vector", "matrix", "long vector", "yaw and pitch", "pitch and yaw", "eye only" };
            ml->Log(MOD, "%s found: eye at site%+lld (event%+lld), %s at eye%+lld, way %d, view %.0f degrees at eye%+lld%s", what, (long long)(is.eye - st), hint ? (long long)(is.eye - hint) : 0LL, K[is.kind], is.dir ? (long long)(is.dir - is.eye) : 0LL, is.conv, camFov(is), is.fov ? (long long)(is.fov - is.eye) : 0LL, is.strict ? ", as the loader knows it" : "");
            return camSee(is, head, eye, dir);
        }
        if (!dumped && now - began > 90000) { dumped = true; Dump(me); }
        return false;
    }
    // the smaller the better: how far it strayed; how far apart the two lie, since a camera keeps its eye and its look side by side, and what lies off is
    // the player's own hand on the mouse, a few degrees from it; an eye before you and below, looking back up, is the point you look at and not the camera
    static double rank(const CamSrc& s, const double* head) { return s.err / s.turned + (s.dir ? 0.4 * std::min(1.0, fabs((double)s.dir - (double)s.eye) / 512) : 0) + (s.kind == 5) + (s.walk < -0.3 ? 1 : 0) + (s.pe[1] < head[1] - 1.2 ? 0.5 : 0); }
    void Dump(const double* me) {                              // for the log, so that it can be found another way
        ml->Log(MOD, "camera: not found in 90 s, the nearest piece is taken. You at %.2f %.2f %.2f, event at site%+lld", me[0], me[1], me[2], hint ? (long long)(hint - site) : 0LL);
        std::sort(all_.begin(), all_.end(), [](const CamSrc& a, const CamSrc& b) { return a.turned - a.err > b.turned - b.err; });
        for (size_t k = 0; k < all_.size() && k < 12; k++) { const CamSrc& s = all_[k]; ml->Log(MOD, "camera: eye site%+lld, kind %d way %d at %+lld: turned %.2f, off %.2f; eye %.2f %.2f %.2f", (long long)(s.eye - site), s.kind, s.conv, s.dir ? (long long)(s.dir - s.eye) : 0LL, s.turned, s.err, s.pe[0], s.pe[1], s.pe[2]); }
        if (hint) for (int row = -4; row < 24; row++) { float f[8]; double d[4]; if (rd(hint + row * 32, f, 32)) { memcpy(d, f, 32); ml->Log(MOD, "camera %+d: %.4g %.4g %.4g %.4g %.4g %.4g %.4g %.4g | %.7g %.7g %.7g %.7g", row * 32, f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], d[0], d[1], d[2], d[3]); } }
    }
};
