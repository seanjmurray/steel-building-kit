// Parts that are bolted together, moved as one body. The game's physics engine moves each part by itself; after each of its steps this looks at what
// the step did to every part: a chain that pulls at one, the ground that stops another. Those pushes are given to the whole, with the whole's mass and
// inertia, and every part gets the speed it has as a piece of the whole. No game in here: the tests run it with the same engine
#pragma once
#include <math.h>
#include <string.h>
#include <algorithm>
#include <array>
#include <vector>
namespace rg {
typedef std::array<double, 3> V; typedef std::array<double, 4> Q; typedef std::array<double, 9> M3;      // a turn: x y z w; a matrix: row by row
static V add(const V& a, const V& b, double k = 1) { return { a[0] + k * b[0], a[1] + k * b[1], a[2] + k * b[2] }; }
static V mul(const V& a, double k) { return { a[0] * k, a[1] * k, a[2] * k }; }
static double dot(const V& a, const V& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static V cross(const V& a, const V& b) { return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] }; }
static double len(const V& a) { return sqrt(dot(a, a)); }
static Q qmul(const Q& a, const Q& b) { return { a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0], a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2] }; }
static Q conj(const Q& a) { return { -a[0], -a[1], -a[2], a[3] }; }
static Q norm(Q a) { const double l = 1 / sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2] + a[3] * a[3]); for (double& x : a) x *= l; return a; }
static V turn(const Q& q, const V& v) { const V u = { q[0], q[1], q[2] }; const V t = mul(cross(u, v), 2); return add(add(v, t, q[3]), cross(u, t)); }
static V vecOf(const Q& a) { const double s = a[3] < 0 ? -2 : 2; return { s * a[0], s * a[1], s * a[2] }; }      // a small turn as axis times angle
static Q spun(const Q& q, const V& w, double dt) { const double a = len(w) * dt; if (a < 1e-12) return q; const double s = sin(a / 2) / (len(w)); return norm(qmul({ w[0] * s, w[1] * s, w[2] * s, cos(a / 2) }, q)); }
static M3 matOf(const Q& q) { const V x = turn(q, { 1, 0, 0 }), y = turn(q, { 0, 1, 0 }), z = turn(q, { 0, 0, 1 }); return { x[0], y[0], z[0], x[1], y[1], z[1], x[2], y[2], z[2] }; }
static V by(const M3& m, const V& v) { return { m[0] * v[0] + m[1] * v[1] + m[2] * v[2], m[3] * v[0] + m[4] * v[1] + m[5] * v[2], m[6] * v[0] + m[7] * v[1] + m[8] * v[2] }; }
static M3 inv(const M3& a) { const double c0 = a[4] * a[8] - a[5] * a[7], c1 = a[5] * a[6] - a[3] * a[8], c2 = a[3] * a[7] - a[4] * a[6], d = 1 / (a[0] * c0 + a[1] * c1 + a[2] * c2); return { c0 * d, (a[2] * a[7] - a[1] * a[8]) * d, (a[1] * a[5] - a[2] * a[4]) * d, c1 * d, (a[0] * a[8] - a[2] * a[6]) * d, (a[2] * a[3] - a[0] * a[5]) * d, c2 * d, (a[1] * a[6] - a[0] * a[7]) * d, (a[0] * a[4] - a[1] * a[3]) * d }; }
struct Part {
    double m; V Id; Q If;                                      // its mass, its inertia along the axes If
    V rx; Q rq;                                                // where its middle is in the whole, and how it is turned there
    V x; Q q; V v, w;                                          // as the engine left it. In
    V V_, W_;                                                  // the speed and spin it is to have. Out
    double s = 1;                                              // how many times that mass the engine took it for in the last step
    V cv, cw; double took = 0; V tug{}; bool pushed;                                     // what it was given last time; the last step met something
};
struct Whole {
    std::vector<Part> p; double M = 0; V X{}, v{}, w{}; Q R{ 0, 0, 0, 1 }; M3 I0{}; bool fresh = true; double off = 0, offTurn = 0; int pushes = 0; double most = 0, times = 1, gave = 0, used = 0; bool held = false, led = false;      // led: v and w are given from outside, whatever pushes. off: how far a part is from its place, at most; held: something under it bears it
    V inertia(const Part& b, const V& a) const { const Q q = qmul(b.q, b.If); V l = turn(conj(q), a); for (int k = 0; k < 3; k++) l[k] *= b.Id[k]; return turn(q, l); }      // a part's inertia times a, in the world
    // x and q of every part must be their right places now
    void Join() {
        M = 0; X = { 0, 0, 0 }; V P{}, L{}; for (auto& b : p) M += b.m, X = add(X, b.x, b.m); X = mul(X, 1 / M); R = { 0, 0, 0, 1 }; I0 = M3{};
        for (auto& b : p) { b.rx = add(b.x, X, -1); b.rq = b.q; P = add(P, b.v, b.m); L = add(L, add(cross(b.rx, mul(b.v, b.m)), inertia(b, b.w)));
            for (int c = 0; c < 3; c++) { V e{}; e[c] = 1; const V i = inertia(b, e); const double r2 = dot(b.rx, b.rx); for (int r = 0; r < 3; r++) I0[3 * r + c] += i[r] + b.m * ((r == c ? r2 : 0) - b.rx[r] * b.rx[c]); } }
        v = mul(P, 1 / M); w = by(inv(I0), L); fresh = true;
    }
    V placeOf(const Part& b) const { return add(X, turn(R, b.rx)); }
    Q turnOf(const Part& b) const { return qmul(R, b.rq); }
    // one step of the engine has been done since the last call. g: what gravity adds to a speed in one second, down
    void Step(double dt, double g) {
        const M3 Ii = [&] { const M3 r = matOf(R), a = inv(I0); M3 t{}, o{}; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++) t[3 * i + j] += r[3 * i + k] * a[3 * k + j]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++) o[3 * i + j] += t[3 * i + k] * r[3 * j + k]; return o; }();
        pushes = 0; held = false; bool heavy = false; for (auto& b : p) heavy |= b.s > 1.01;
        if (!fresh) {
            // what the engine did to all of them together. Parts that touch each other push each other, and in the sum that is nothing. What is left came from outside
            v[1] -= g * dt; V P{}, L{}; struct C { V n, r; double want, k; bool spin; }; std::vector<C> c;
            for (auto& b : p) {
                V d = add(b.v, b.cv, -1); d[1] += g * dt; const V s = add(b.w, b.cw, -1); b.pushed = false; b.took = 0; b.tug = { 0, 0, 0 }; const double dv = len(d), ds = len(s); if (dv < 0.004 && ds < 0.004) continue;
                const V a = add(b.x, X, -1), Pi = mul(d, b.m * b.s), Li = mul(inertia(b, s), b.s); P = add(P, Pi); L = add(L, add(cross(a, Pi), Li)); if (dv < 0.02 && ds < 0.02) continue; b.pushed = true; b.took = b.m * b.s * dv; b.tug = Pi; pushes++;
                if (dv >= 0.02) { const V n = mul(d, 1 / dv); V r = mul(cross(Pi, Li), 1 / dot(Pi, Pi)); if (len(r) > 15) r = mul(r, 15 / len(r)); c.push_back({ n, add(a, r), dot(add(b.v, cross(b.w, r)), n), b.m * b.s * dv, false }); held |= n[1] > 0.7 && a[1] + r[1] < 0; }
                else c.push_back({ mul(s, 1 / ds), a, dot(b.w, s) / ds, len(Li), true });
            }
            const V v0 = add(v, { 0, g * dt, 0 }), w0 = w;
            // the engine stopped or pulled one part with that part's mass. The whole is heavier: the same push, as many times as it takes to give the whole what the part got
            const V dV = mul(P, 1 / M), dW = by(Ii, L); double up_ = 0, low = 0; for (auto& q : c) { const double now = q.spin ? dot(w, q.n) : dot(add(v, cross(w, q.r)), q.n), gain = q.spin ? dot(dW, q.n) : dot(add(dV, cross(dW, q.r)), q.n); up_ += q.k * gain * (q.want - now); low += q.k * gain * gain; }
            double k_ = low > 1e-15 ? up_ / low : 1; k_ = std::max(heavy ? .3 : 1.0, std::min(k_, 200.0)); v = add(v, dV, k_); w = add(w, dW, k_); times = k_; { const double p_ = len(P); gave += (p_ - gave) / 60; used += (p_ * k_ - used) / 60; }      // over the last second: what the engine gave, and what the whole took of it
            if (led) v = v0, w = w0;
            if (most > 0) { const double a = len(v), b = len(w); if (a > most) v = mul(v, most / a); if (b > .5) w = mul(w, .5 / b); }      // just taken up again: gently
            X = add(X, v, dt); R = spun(R, w, dt);
        }
        // the whole goes a little toward the parts that something pushed: they know best where the chain and the ground are
        double most = 0, all = 0; V e{}, t{}; double r2 = 0; off = offTurn = 0; for (auto& b : p) { const V d = add(b.x, placeOf(b), -1); off = std::max(off, len(d)); offTurn = std::max(offTurn, len(vecOf(qmul(b.q, conj(turnOf(b)))))); const double k = b.m * (b.pushed ? 1 : 0.02); all += k; most = std::max(most, k); e = add(e, d, k); }
        if (!fresh) { e = mul(e, 1 / all); for (auto& b : p) { const double k = b.m * (b.pushed ? 1 : 0.02); const V a = turn(R, b.rx), d = add(add(b.x, placeOf(b), -1), e, -1); t = add(t, cross(a, d), k); r2 += k * dot(a, a); } X = add(X, e, 0.2); if (r2 > 1e-6) R = spun(R, mul(t, 0.2 / r2), 1); }
        for (auto& b : p) {
            const V a = turn(R, b.rx); V d = add(add(X, a), b.x, -1), s = vecOf(qmul(turnOf(b), conj(b.q))); const double k = 0.3 / dt, ld = len(d) * k, ls = len(s) * k; d = mul(d, ld > 1.5 ? 1.5 / len(d) : k); s = mul(s, ls > 1.5 ? 1.5 / len(s) : k);
            b.V_ = add(add(v, cross(w, a)), d); if (led) b.V_[1] += g * dt; b.W_ = add(w, s);      // led: what gravity takes in the next step is given before, so nothing leans on anything and a push is a pull
            b.cv = b.V_; b.cw = b.W_; }
        fresh = false;
    }
};
}
