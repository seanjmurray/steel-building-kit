// The floors, roofs and ready-made bays of the frame: how large each is, and whether it is half a bay, cut corner to corner. Such a corner piece has its
// right angle at -x, -z; its long side runs through its origin
#pragma once
#include <math.h>
#include <string.h>
struct FrameTop { const char* id; double hx, hz; bool cut; };
static const FrameTop FRAMETOPS[] = { { "stl_m_deck", 4, 4, false }, { "stl_m_open", 4, 4, false }, { "stl_m_roof", 4, 4, false }, { "stl_m_sky", 4, 4, false }, { "stl_m_slab", 4, 4, false },
    { "stl_m_deck4", 4, 2, false }, { "stl_m_deck_q", 2, 2, false }, { "stl_m_deck_c", 4, 4, true }, { "stl_m_deck_c4", 2, 2, true }, { "stl_m_open4", 2, 4, false },
    { "stl_m_roof4", 4, 2, false }, { "stl_m_roof_q", 2, 2, false }, { "stl_m_roof_c", 4, 4, true }, { "stl_m_roof_c4", 2, 2, true },
    { "stl_m_slab4", 4, 2, false }, { "stl_m_slab_q", 2, 2, false }, { "stl_m_slab_c", 4, 4, true }, { "stl_m_slab_c4", 2, 2, true },
    { "stl_m_fdk", 4, 4, false }, { "stl_m_fdk4", 4, 2, false }, { "stl_m_fdk_q", 2, 2, false } };      // the last three: forms to pour a floor on, gone once it is hard
static const FrameTop* frameTop(const char* id) { if (strncmp(id, "stl_m_", 6)) return 0; for (auto& t : FRAMETOPS) if (!strcmp(t.id, id)) return &t; return 0; }
static bool frameForm(const char* id) { return !strncmp(id, "stl_m_fdk", 9); }
static bool frameSlab(const char* id) { return !strncmp(id, "stl_m_slab", 10); }
static bool frameIn(const FrameTop& t, double x, double z, double more) { return fabs(x) < t.hx + more && fabs(z) < t.hz + more && (!t.cut || x + z < 1.4142 * more); }
static void frameTurn(double yaw, double x, double z, double* o) { const double c = cos(yaw), s = sin(yaw); o[0] = x * c + z * s; o[1] = -x * s + z * c; }
// do two of them, each at x, z with its turn, lie over each other: more than edge to edge
static bool frameOver(const FrameTop& a, const double* pa, double ya, const FrameTop& b, const double* pb, double yb) {
    for (int w = 0; w < 2; w++) { const FrameTop& s = w ? b : a; const FrameTop& o = w ? a : b; const double* ps = w ? pb : pa; const double* po = w ? pa : pb; const double ys = w ? yb : ya, yo = w ? ya : yb;
        for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) { const double x = (i - 1.5) / 2 * s.hx * 0.98, z = (j - 1.5) / 2 * s.hz * 0.98; if (s.cut && x + z > -0.2) continue; double q[2], r[2]; frameTurn(ys, x, z, q); frameTurn(-yo, ps[0] + q[0] - po[0], ps[1] + q[1] - po[1], r); if (frameIn(o, r[0], r[1], -0.1)) return true; } }
    return false;
}
struct FrameEdge { double nx, nz, mx, mz, len; };              // which way it faces, its middle, its length
static int frameEdges(const FrameTop& t, FrameEdge* e) {
    int n = 0; e[n++] = { -1, 0, -t.hx, 0, 2 * t.hz }; e[n++] = { 0, -1, 0, -t.hz, 2 * t.hx }; if (t.cut) { const double k = 0.70710678; e[n++] = { k, k, 0, 0, 2 * t.hx / k }; } else e[n++] = { 1, 0, t.hx, 0, 2 * t.hz }, e[n++] = { 0, 1, 0, t.hz, 2 * t.hx };
    return n;
}
