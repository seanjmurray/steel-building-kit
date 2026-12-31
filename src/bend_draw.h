// Steel that bends. The models are drawn in parts (s/bend.py): a beam in lengths, a floor in fields. Each part is moved and skewed as it is drawn, so that they still meet:
// p' = p + N (s + g . (pivot - middle)), and every axis gets N times its own share of g. Straight steel is not touched, and costs one look at a bit. The tick (bend.h) says what bends
#pragma once
#include "parts_t.h"
struct BendPart { double up, c[3], s, g[3]; };                 // up: its pivot, c: its middle, both in the piece. s, g: the piece's own bend there, and how it changes along its axes
struct BendPiece { uintptr_t machine; double o[3], ax[9]; bool moves = false, fast = false, bent = false; double w, foot; int axis = 0; std::vector<BendPart> p; bool kink = false; double K[3] = { 0, 0, 0 }, k0 = 0, kL = 1; int kAx = 1; };      // w: how much of the sag it follows; foot: over this height it is pressed together, 1e9: it is not
struct SagNow { double c[3], R, d; };                          // round this post, that far, so deep
struct BendScene { std::vector<BendPiece> v; std::vector<SagNow> sags; std::unordered_map<uintptr_t, int> by; std::unordered_map<long long, std::vector<std::pair<int, int>>> at; unsigned char bits[1024], cells[1024]; };
static const bool bendWish = false;      // 31 Dec: a bend that is only drawn does not fit what one bumps into, and the game's shapes cannot be bent: left out (Sean). The models are in one part again (s/bend.py)
static BendScene bendNow; static SRWLOCK bendLock = SRWLOCK_INIT; static volatile bool bendAny; static volatile unsigned bendHits[2];      // how its items were known: by the piece, by the place
static unsigned bendBit(uintptr_t m) { return (unsigned)((m >> 4) * 2654435761u >> 19) & 8191; }
static long long bendCell(double x, double z) { return ((long long)floor(x * 2) << 32) ^ (unsigned)(int)floor(z * 2); }
static unsigned cellBit_(long long c) { return (unsigned)((unsigned long long)c * 0x9E3779B97F4A7C15ull >> 51) & 8191; }
// how deep it sags at this place, and the slope: steep at the lost post, flat where the next posts stand, as a beam that is held at one end
static double sagAt(const SagNow& s, double x, double z, double* gx, double* gz) {
    const double dx = x - s.c[0], dz = z - s.c[2], d = sqrt(dx * dx + dz * dz + .25); if (d >= s.R) return *gx = *gz = 0; const double q = 1 - d / s.R, w = q * q * (3 - q) / 2, e = -(6 * q - 3 * q * q) / 2 / s.R / d * s.d; *gx = e * dx; *gz = e * dz; return w * s.d;
}
static void BendItem(const BendScene& B, const BendPiece& P, const BendPart& q, double* p, float* A, int row, int col) {      // A: its axis k, coordinate j at A[k * row + j * col]
    double X[3][3], P0[3] = { p[0], p[1], p[2] }, Y[3][3]; for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) X[k][j] = Y[k][j] = A[k * row + j * col]; const double r[3] = { -q.c[0], q.up - q.c[1], -q.c[2] };      // from its middle to its pivot
    if (P.bent) { const double* N = X[P.axis]; const double s = q.s + q.g[0] * r[0] + q.g[1] * r[1] + q.g[2] * r[2]; for (int j = 0; j < 3; j++) { p[j] += N[j] * s; for (int k = 0; k < 3; k++) Y[k][j] += N[j] * q.g[k]; } }
    // a length that was cut and still hangs by its one end: the other end stands off, by K, and what is between goes along with it
    if (P.kink) { const double t = ((P.kAx == 1 ? q.up : 0) - P.k0) / P.kL; for (int j = 0; j < 3; j++) p[j] += P.K[j] * t, Y[P.kAx][j] += P.K[j] / P.kL; }
    if (P.w > 0) {
        double c[3], v[3], u = 0, g[3] = { 0, 0, 0 }; for (int j = 0; j < 3; j++) v[j] = X[0][j] * r[0] + X[1][j] * r[1] + X[2][j] * r[2], c[j] = P0[j] - v[j]; double k = 1, dk = 0; if (P.foot < 1e8) k = std::max(0.0, std::min(1.0, (c[1] - P.foot) / 4.5)), dk = k > 0 && k < 1 ? 1 / 4.5 : 0;
        for (auto& s : B.sags) { if (P.foot > 1e8 && c[1] < s.c[1] - .3) continue; double gx, gz; const double D = sagAt(s, c[0], c[2], &gx, &gz) * P.w; u -= k * D; g[0] -= k * gx * P.w; g[2] -= k * gz * P.w; g[1] -= dk * D; }
        p[1] += u + g[0] * v[0] + g[1] * v[1] + g[2] * v[2]; for (int a = 0; a < 3; a++) Y[a][1] += g[0] * X[a][0] + g[1] * X[a][1] + g[2] * X[a][2];
    }
    for (int a = 0; a < 3; a++) for (int j = 0; j < 3; j++) A[a * row + j * col] = (float)Y[a][j];
}
static void BendDraw(uintptr_t object, uint8_t* item, bool back) {      // back: only give an item back that was kept from the picture before
    struct Was { double p[3], wp[3]; float A[12], wA[12]; }; static std::unordered_map<uint8_t*, Was> was; if (!bendAny && was.empty()) return; double* p = (double*)(item + 0x40); float* A = (float*)item;
    if (back) { if (was.empty()) return; auto w = was.find(item); if (w == was.end()) return; if (!memcmp(p, w->second.wp, 24) && !memcmp(A, w->second.wA, 48)) memcpy(p, w->second.p, 24), memcpy(A, w->second.A, 48); was.erase(w); return; }
    if (!bendAny) return; AcquireSRWLockShared(&bendLock); struct Free { ~Free() { ReleaseSRWLockShared(&bendLock); } } free_; const BendScene& B = bendNow; const unsigned b = bendBit(object); int at = -1, part = -1; static int row = 0;      // 4: its axes stand in rows, 1: in columns
    if (B.bits[b >> 3] >> (b & 7) & 1) { auto i = B.by.find(object); if (i != B.by.end()) at = i->second, bendHits[0]++; }
    if (at < 0) { const long long c = bendCell(p[0], p[2]); const unsigned k = cellBit_(c); if (!(B.cells[k >> 3] >> (k & 7) & 1)) return; auto i = B.at.find(c); if (i == B.at.end()) return; for (auto& q : i->second) { const BendPiece& P = B.v[q.first]; const double u = P.p[q.second].up; bool same = true; for (int j = 0; j < 3; j++) same &= fabs(P.o[j] + P.ax[3 + j] * u - p[j]) < .012; if (same) { at = q.first; part = q.second; bendHits[1]++; break; } } if (at < 0) return; }
    const BendPiece& P = B.v[at]; double L[2] = { 0, 0 }; for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) L[0] += fabs(A[4 * k + j] - P.ax[3 * k + j]), L[1] += fabs(A[4 * j + k] - P.ax[3 * k + j]); if (!row && std::min(L[0], L[1]) < .1 && fabs(L[0] - L[1]) > .3) { row = L[0] < L[1] ? 4 : 1; ml->Log(MOD, "bending: axes in %s", row == 4 ? "rows" : "columns"); } if (!row) { if (std::max(L[0], L[1]) > .02) return; } const int R = row ? row : 4, C = R == 4 ? 1 : 4;
    if (part < 0) {                                            // which of its parts: they turn about points right over each other. One that moves is drawn a little ahead of what the tick knew
        static uintptr_t of; static double base[3]; double o[3] = { P.o[0], P.o[1], P.o[2] }; if (P.moves) { if (of != object || fabs(p[0] - base[0]) + fabs(p[1] - base[1]) + fabs(p[2] - base[2]) > 1.2) {
            double l[3], b = .024, up = 0; for (int k = 0; k < 3; k++) l[k] = A[k * R] * (p[0] - o[0]) + A[k * R + C] * (p[1] - o[1]) + A[k * R + 2 * C] * (p[2] - o[2]); if (!P.fast) for (auto& q : P.p) { const double e = fabs(l[0]) + fabs(l[2]) + fabs(l[1] - q.up); if (e < b) b = e, up = q.up; } for (int j = 0; j < 3; j++) base[j] = p[j] - up * A[R + j * C]; of = object; } memcpy(o, base, sizeof o); } double l[3]; for (int k = 0; k < 3; k++) l[k] = A[k * R] * (p[0] - o[0]) + A[k * R + C] * (p[1] - o[1]) + A[k * R + 2 * C] * (p[2] - o[2]);
        double best = P.moves ? .03 : .024; for (size_t q = 0; q < P.p.size(); q++) { const double e = fabs(l[0]) + fabs(l[2]) + fabs(l[1] - P.p[q].up); if (e < best) best = e, part = (int)q; } if (part < 0) return; }
    Was w; memcpy(w.p, p, 24); memcpy(w.A, A, 48); BendItem(B, P, P.p[part], p, A, R, C); memcpy(w.wp, p, 24); memcpy(w.wA, A, 48); if (was.size() > 8192) was.clear(); was[item] = w;
}
