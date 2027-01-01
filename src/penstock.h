// The way of the big pipe from a river intake to its turbine: up out of the intake, over the bank, along the ground, down a cliff close to its face, and straight into the turbine.
// Pure arithmetic, tried in gtest/penstock.cpp. What it gives is at most PEN_RODS lengths: pipe, a collar at each bend, and piers under it
#pragma once
static const int PIPE = 40, PEN_RODS = 48; static const double PEN_R = .42;
struct PenRod { double a[3], b[3], r; }; struct PenWay { double from[3], top[2], in[3], to[3]; };      // top: where it leaves the intake's box behind. in: where it turns straight for the turbine, to: the turbine's mouth
static void penAt(const PenWay& w, int k, double* x, double* z) { const double t = k / (double)PIPE; *x = w.top[0] + (w.in[0] - w.top[0]) * t; *z = w.top[1] + (w.in[2] - w.top[1]) * t; }      // where the ground is asked for
static double penLine(double px, double py, double ax, double ay, double bx, double by) { const double dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy, t = l < 1e-12 ? 0 : std::max(0.0, std::min(1.0, ((px - ax) * dx + (py - ay) * dy) / l)); return hypot(px - ax - dx * t, py - ay - dy * t); }
static std::vector<PenRod> Penstock(const PenWay& w, const std::vector<double>& ground) {
    const int N = PIPE; const double len = std::max(.1, hypot(w.in[0] - w.top[0], w.in[2] - w.top[1])), ds = len / N; std::vector<double> g(N + 1), y(N + 1); const bool known = (int)ground.size() == N + 1;
    for (int k = 0; k <= N; k++) { const double t = k / (double)N, line = w.from[1] + (w.in[1] - w.from[1]) * t - 1.2; g[k] = known && ground[k] > -1e5 ? ground[k] : line; }
    const int by_ = std::max(1, (int)ceil(.8 / ds)); for (int k = 0; k <= N; k++) { double top = g[k]; for (int m = std::max(0, k - by_); m <= std::min(N, k + by_); m++) top = std::max(top, g[m]); y[k] = top + PEN_R + .22; }      // over the ground here and a step to each side, so that it clears an edge
    y[0] = std::max(y[0], w.from[1] + .7); y[N] = std::max(y[N], w.in[1]);
    // the fewest straight lengths that stay over the ground and never far from it
    std::vector<int> way; for (double far_ = 1.1; far_ < 60; far_ *= 1.5) {
        std::vector<double> cost(N + 1, 1e9); std::vector<int> by(N + 1, -1); cost[0] = 0;
        for (int j = 1; j <= N; j++) for (int i = 0; i < j; i++) { if (cost[i] > 1e8) continue; bool ok = true; double area = 0;
            for (int k = i + 1; k < j && ok; k++) { const double c = y[i] + (y[j] - y[i]) * (k - i) / (j - i); if (c < y[k] - .12) { ok = false; break; } double d = 1e9; for (int m = i; m < j && d > far_; m++) d = std::min(d, penLine(k * ds, c, m * ds, y[m], (m + 1) * ds, y[m + 1])); if (d > far_) ok = false; area += std::max(0.0, c - y[k]); }
            if (!ok) continue;
            const double c = cost[i] + 1 + .02 * area * ds; if (c < cost[j]) cost[j] = c, by[j] = i; }
        way.clear(); for (int j = N; j >= 0; j = by[j]) { way.push_back(j); if (!j) break; if (by[j] < 0) { way.clear(); break; } } if (!way.empty() && way.size() <= 11) break; }
    std::reverse(way.begin(), way.end()); if (way.empty()) way = { 0, N };
    typedef std::array<double, 3> V; std::vector<V> p; p.push_back({ w.from[0], w.from[1], w.from[2] }); p.push_back({ w.from[0], y[0], w.from[2] });      // up out of the box
    for (int k : way) { double x, z; penAt(w, k, &x, &z); p.push_back({ x, y[k], z }); } if (y[N] > w.in[1] + .05) p.push_back({ w.in[0], w.in[1], w.in[2] }); p.push_back({ w.to[0], w.to[1], w.to[2] });
    auto dist = [](const V& a, const V& b) { return sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); };
    for (size_t k = 1; k + 1 < p.size();) if (dist(p[k], p[k - 1]) < .35) p.erase(p.begin() + k); else k++;
    // a sharp bend is made of two soft ones
    std::vector<V> q; for (size_t k = 0; k < p.size(); k++) { if (k == 0 || k + 1 == p.size()) { q.push_back(p[k]); continue; } const double a = dist(p[k], p[k - 1]), b = dist(p[k + 1], p[k]); double dot = 0; for (int j = 0; j < 3; j++) dot += (p[k][j] - p[k - 1][j]) * (p[k + 1][j] - p[k][j]); dot /= a * b; if (dot > .999) continue;
        if (dot > .87) { q.push_back(p[k]); continue; } const double c = std::min(.75, .45 * std::min(a, b)); V u, v; for (int j = 0; j < 3; j++) u[j] = p[k][j] + (p[k - 1][j] - p[k][j]) * c / a, v[j] = p[k][j] + (p[k + 1][j] - p[k][j]) * c / b; q.push_back(u); q.push_back(v); }
    std::vector<PenRod> R; auto rod = [&](const V& a, const V& b, double r) { if ((int)R.size() >= PEN_RODS) return; PenRod e; for (int j = 0; j < 3; j++) e.a[j] = a[j], e.b[j] = b[j]; if (hypot(e.b[0] - e.a[0], e.b[2] - e.a[2]) < .004) e.b[0] += .004; e.r = r; R.push_back(e); };
    for (size_t k = 0; k + 1 < q.size(); k++) rod(q[k], q[k + 1], PEN_R);
    for (size_t k = 1; k + 1 < q.size(); k++) { const double a = dist(q[k], q[k - 1]), b = dist(q[k + 1], q[k]); V d, u, v; double l = 0; for (int j = 0; j < 3; j++) d[j] = (q[k][j] - q[k - 1][j]) / a + (q[k + 1][j] - q[k][j]) / b, l += d[j] * d[j]; l = sqrt(std::max(l, 1e-9)); for (int j = 0; j < 3; j++) u[j] = q[k][j] - d[j] / l * .24, v[j] = q[k][j] + d[j] / l * .24; rod(u, v, PEN_R + .07); }      // a collar on each bend
    // piers, every seven metres or so, where the ground is near enough below
    double gone = 0, next = 4; for (size_t k = 0; k + 1 < q.size(); k++) { const double l = dist(q[k], q[k + 1]), flat_ = hypot(q[k + 1][0] - q[k][0], q[k + 1][2] - q[k][2]);
        for (; next < gone + l; next += 7) { const double t = (next - gone) / l, x = q[k][0] + (q[k + 1][0] - q[k][0]) * t, z = q[k][2] + (q[k + 1][2] - q[k][2]) * t, yy = q[k][1] + (q[k + 1][1] - q[k][1]) * t; if (flat_ < .6 * l) continue;      // none under a steep length
            const double s = ((x - w.top[0]) * (w.in[0] - w.top[0]) + (z - w.top[1]) * (w.in[2] - w.top[1])) / (len * len) * N; const int m = (int)floor(s); if (m < 0 || m >= N || fabs(g[m + 1] - g[m]) > 1.2) continue;
            const double gr = g[m] + (g[m + 1] - g[m]) * (s - m); if (yy - gr < .3 || yy - gr > 4) continue; rod({ x, yy - .3, z }, { x, gr - .3, z }, .2); }
        gone += l; }
    return R;
}
