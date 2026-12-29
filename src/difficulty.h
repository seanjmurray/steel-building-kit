// How hard bolting is; the host's setting counts for everyone. Easy: pieces snap from farther, one press bolts all of it. Normal: as it was.
// Hard: a piece bolts only where it fits, and corner by corner. The first bolt holds it
enum { EASY, NORMAL, HARD }; static int level_ = NORMAL;
static const double FIT_SIDE = 0.40, FIT_UP = 0.60, FIT_TURN = 8 / 57.29578;      // what Hard lets pass: m to the side, m up or down, turned
static double snapWithin(const char* id) { return within(id) * (level_ == EASY && steel(id) ? 1.6 : 1); }
// a turn that looks the same is the same: a square piece after a quarter, most after a half, one with a cut corner or a stair opening never
static double fitTurn(const char* id, double is, double want) { const FrameTop* f = frameTop(id); const double PI2 = 6.283185307179586, sym = oneWay(id) || (f && (f->cut || !strncmp(id, "stl_m_open", 10))) ? PI2 : !strcmp(id, "stl_m_col") || (f && f->hx == f->hz) || (addPiece(id) && addPiece(id)->same == 4) ? PI2 / 4 : PI2 / 2; return remainder(want - is, sym); }
static bool fitsHard(const SBPlaced& p, const double to[3], double yaw) { return hypot(to[0] - p.at[0], to[2] - p.at[2]) <= FIT_SIDE && fabs(to[1] - p.at[1]) <= FIT_UP && fabs(fitTurn(p.id, p.yaw, yaw)) <= FIT_TURN; }
// what is left to do, as you see it from where you look: "0.8 m left, 0.3 m away, down 0.9 m, turn 14 left"
static std::string fitSay(const SBPlaced& p, const double to[3], double yaw, const double* dir) {
    const double dx = to[0] - p.at[0], dz = to[2] - p.at[2], up = to[1] - p.at[1], t = fitTurn(p.id, p.yaw, yaw) * 57.29578; std::string o; char b[48]; auto say = [&](const char* f, double v, const char* w) { snprintf(b, sizeof b, f, v, w); o += (o.empty() ? "" : ", ") + std::string(b); };
    if (hypot(dx, dz) > FIT_SIDE) { const double l = dir ? hypot(dir[0], dir[2]) : 0; if (l < 0.05) say("%.1f m%s to the side", hypot(dx, dz), ""); else { const double fx = dir[0] / l, fz = dir[2] / l, ahead = dx * fx + dz * fz, right = -dx * fz + dz * fx; if (fabs(right) >= 0.15) say("%.1f m %s", fabs(right), right > 0 ? "right" : "left"); if (fabs(ahead) >= 0.15) say("%.1f m %s", fabs(ahead), ahead > 0 ? "away from you" : "toward you"); } }
    if (fabs(up) > FIT_UP) say("%.1f m %s", fabs(up), up > 0 ? "up" : "down"); if (fabs(t) > FIT_TURN * 57.29578) say("turn it %.0f degrees %s", fabs(t), t > 0 ? "left" : "right");
    return o.empty() ? "Fits" : o.compare(0, 4, "turn") ? "Move it " + o : "T" + o.substr(1);
}
// the corners of one end: where its bolts sit. A piece without any counts as one; where there are more than four, neighbours count as one
static int cornersOf(const char* id, int end) { int k = 0; for (auto& s : SPOTS) k += s.end == end && !strcmp(s.id, id); return std::min(4, std::max(1, k)); }
static int spotsOf(const char* id, int end) { int k = 0; for (auto& s : SPOTS) k += s.end == end && !strcmp(s.id, id); return k; }
static int cornerOfSpot(int j, int spots) { return spots > 4 ? j * 4 / spots : j; }
static bool cornerIn(const char* id, int end, int k, const SBPlaced& p, double w[3]) { int j = 0; const int all_ = spotsOf(id, end); for (auto& s : SPOTS) if (s.end == end && !strcmp(s.id, id) && cornerOfSpot(j++, all_) == k) { const double q[3] = { s.at[0], s.at[1], s.at[2] }; SB_World(p.at, p.yaw, q, w); return true; } return false; }
static unsigned cornersAt(unsigned all_, int end) { return all_ >> (8 * end) & 255; }
static int nextCorner(const SBPlaced& p, int end, unsigned have, const Look* l, const double* me) {      // of those still open: the one you look at, or stand at
    int best = 0; double d = 1e9; const int n = cornersOf(p.id, end); for (int k = 0; k < n; k++) { if (have >> k & 1) continue; double w[3], e; if (!cornerIn(p.id, end, k, p, w)) return k;
        if (l) { const double v[3] = { w[0] - l->eye[0], w[1] - l->eye[1], w[2] - l->eye[2] }, t = std::max(0.1, v[0] * l->dir[0] + v[1] * l->dir[1] + v[2] * l->dir[2]), q[3] = { v[0] - t * l->dir[0], v[1] - t * l->dir[1], v[2] - t * l->dir[2] }; e = sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]) / t; } else e = hypot(w[0] - me[0], w[2] - me[2]);
        if (e < d) d = e, best = k; } return best;
}
// a piece hung a quarter or half turn round is set down the way its place says: then the end you are at has another number. This finds it, and its corner
static void settled(const SBPlaced& p, const double to[3], double yaw, int& end, int& corner) {
    const Joint* J = jointsOf(p.id); SBPlaced q = p; memcpy(q.at, to, sizeof q.at); q.yaw = (float)yaw; double c0[3]; const bool has = cornerIn(p.id, end, corner, p, c0);
    if (J && J->n > 1 && end < J->n) { double a[3] = { J->p[end][0], 0, J->p[end][1] }, w[3], best = 1e9; SB_World(p.at, p.yaw, a, w); int e = end; for (int k = 0; k < J->n; k++) { double b[3] = { J->p[k][0], 0, J->p[k][1] }, v[3]; SB_World(q.at, q.yaw, b, v); const double d = hypot(v[0] - w[0], v[2] - w[2]) - (k == end ? 0.01 : 0); if (d < best) best = d, e = k; } end = e; }
    if (has) { double best = 1e9, v[3]; int c = 0; const int n = cornersOf(p.id, end); for (int k = 0; k < n; k++) if (cornerIn(p.id, end, k, q, v)) { const double d = hypot(v[0] - c0[0], v[2] - c0[2]); if (d < best) best = d, c = k; } corner = c; }
}
// one press on an end: puts in what it puts in at this level. true: that end is done
static bool turnBolts(Nail& k, const char* id, int end, int corner) {
    if (level_ == EASY) { k.mask = k.full; k.corners = 0; return true; } if (level_ == HARD) { const int n = cornersOf(id, end); k.corners |= 1u << (8 * end + std::min(n - 1, std::max(0, corner))); if (cornersAt(k.corners, end) != (1u << n) - 1) return false; }
    k.mask |= k.full == 1 ? 1 : 1 << end; return true;
}
static void keepBolts(const SBPlaced& p, const Nail& k) { remember(p, k.mask == k.full ? 0 : k.mask ? k.mask : 128); }      // 128: held, but no end done yet
static std::string boltsSay(const Nail& k, const char* id, int end, bool done_) { if (done_) return boltedNow(k.mask, k.full); char b[64]; snprintf(b, sizeof b, "%d of %d corners bolted here", count_((int)cornersAt(k.corners, end)), cornersOf(id, end)); return b; }
static void readLevel(bool guest, bool linked, const std::map<std::string, std::string>& view) {
    static DWORD at; const DWORD now = GetTickCount(); if (guest) { auto q = view.find("#level"); if (linked && q != view.end()) level_ = std::min(2, std::max(0, atoi(q->second.c_str()))); return; }
    if (at && now - at < 500) return; at = now ? now : 1; char v[16] = ""; ml->Setting(MOD, "difficulty", v, sizeof v); level_ = !strcmp(v, "easy") ? EASY : !strcmp(v, "hard") ? HARD : NORMAL;
}
