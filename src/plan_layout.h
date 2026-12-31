// What a site plan is made of: from a few numbers to every piece, where it goes. No game in here: the window, the site and the tests share it.
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "plan_plants.h"                                       // PLANTPIECES, PLANTKINDS: whole plants. Written by map/plants.py
#include "plan_parts.h"                                        // PLANPARTS: name, price, mass and size of each piece. Written by steel.py
struct PlanSet { int type, a, b, c, base, walls, ghost, paint, cut, small; };      // type 0 frame building: a x b bays, c floors, cut 1: its corners at 45 degrees, small 1: bays of 4 m; 1 hall: a bays, c machine (0, 1 steelworks, 2 workshop, 3 coal press); 2 bridge: a spans of b (0: 6, 1: 12, 2: 24 m), c 0 wide, 1 narrow, base 1: rail decks; 3 plant: which one of PLANTKINDS, from 1; b 1: with its office, and generators
struct PlanPiece { const PlanPart* part; double p[3]; float yaw; int step; };
struct PlanLine { double a[2], b[2]; };                        // painted on the ground: x, z
struct Plan { std::vector<PlanPiece> pieces; std::vector<std::string> steps; std::vector<PlanLine> lines; std::vector<std::array<double, 2>> cones; double concrete, usd, heavy, x0, x1, z0, z1; const PlanPart* heaviest; std::string title, pour, forms; };
static const PlanPart* planPart(const char* id) { for (auto& p : PLANPARTS) if (!strcmp(p.id, id)) return &p; return 0; }
static const double PLAN_PI = 3.14159265358979, PLAN_AHEAD = 4, PLAN_STOREY = 5.005;
// the boards round a floor of a x b metres, as few as there can be: ours of 13, 9, 8 and 5 m, CZ's of 3, 2 and 1. A post at each corner and between any two boards
static std::string planForms(int a, int b) {
    static const int L[7] = { 13, 9, 8, 5, 3, 2, 1 }; int use[7] = {}, posts = 0; for (int side : { a, b }) { std::vector<int> best(side + 1, 0), how(side + 1, 0); for (int m = 1; m <= side; m++) { best[m] = 1 << 20; for (int k = 0; k < 7; k++) if (L[k] <= m && best[m - L[k]] + 1 < best[m]) best[m] = best[m - L[k]] + 1, how[m] = k; } for (int m = side; m > 0; m -= L[how[m]]) use[how[m]] += 2, posts += 2; }
    std::string o; char c[32]; for (int k = 0; k < 7; k++) if (use[k]) { snprintf(c, sizeof c, "%s%d x %d m", o.empty() ? "" : ", ", use[k], L[k]); o += c; } snprintf(c, sizeof c, " and %d posts", posts); return o + c;
}
static PlanSet PlanOf(const std::vector<std::string>& f) {
    auto n = [&](size_t k, int lo, int hi) { return std::min(hi, std::max(lo, k < f.size() ? atoi(f[k].c_str()) : lo)); };
    PlanSet s; s.type = n(0, 0, 3); if (s.type == 3) return PlanSet{ 3, n(1, 1, PLANTS_), n(2, 0, *PLANTKINDS[n(1, 1, PLANTS_) - 1].choice ? 1 : 0), 0, 1, 0, n(6, 0, 2), n(7, 0, 1), 0, 0 };
    s.a = n(1, 1, s.type == 1 ? 8 : 4); s.b = n(2, s.type == 2 ? 0 : 1, s.type == 2 ? 2 : 4); s.c = n(3, s.type == 0 ? 1 : 0, s.type == 2 ? 1 : 3); s.base = n(4, 0, 1); s.walls = n(5, 0, 1); s.ghost = n(6, 0, 2); s.paint = n(7, 0, 1); s.cut = s.type ? 0 : n(8, 0, 1); s.small = s.type ? 0 : n(9, 0, 1); return s;
}
static std::string PlanText(const PlanSet& s) { char b[64]; const int n = snprintf(b, sizeof b, "%d~%d~%d~%d~%d~%d~%d~%d", s.type, s.a, s.b, s.c, s.base, s.walls, s.ghost, s.paint); if (s.cut || s.small) snprintf(b + n, sizeof b - n, "~%d~%d", s.cut, s.small); return b; }
static bool planSame(const char* built, const char* planned) {      // what may stand there instead
    if (!strcmp(built, planned)) return true;
    static const char* const LIKE[][6] = { { "stl_m_wall4", "stl_m_win4", "stl_m_door4", 0 }, { "stl_m_wall_d", "stl_m_win_d", 0 }, { "stl_m_wall_d4", "stl_m_win_d4", 0 }, { "stl_m_wall", "stl_m_win", "stl_m_glass", "stl_m_gate", "stl_m_door", 0 }, { "stl_m_deck", "stl_m_open", 0 }, { "stl_m_roof", "stl_m_sky", 0 }, { "stl_slab", "stl_slab_r", 0 }, { "stl_slab2", "stl_slab2_r", 0 } };
    for (auto& g : LIKE) { bool x = false, y = false; for (int k = 0; k < 6 && g[k]; k++) x |= !strcmp(g[k], built), y |= !strcmp(g[k], planned); if (x && y) return true; } return false;
}
static double planTurn(const char* id) { return !strncmp(id, "stl_m_slab_c", 12) ? 2 * PLAN_PI : !strncmp(id, "stl_m_", 6) ? PLAN_PI / 2 : PLAN_PI; }      // a foundation looks the same after so much of a turn
struct PlanBox { double lo[3], hi[3]; };
static std::vector<PlanBox> planBoxes(const PlanPart& p) {      // what it is drawn as: its box, but half a bay in steps along its long side
    const bool half = strstr(p.id, "_c") && !strncmp(p.id, "stl_m_", 6) && !strstr(p.id, "_col"); std::vector<PlanBox> o; PlanBox b; memcpy(b.lo, p.lo, sizeof b.lo); memcpy(b.hi, p.hi, sizeof b.hi); if (!half) { o.push_back(b); return o; }
    const double h = p.id[strlen(p.id) - 1] == '4' ? 2 : 4; for (int k = 0; k < 4; k++) { b.lo[0] = -h + k * h / 2; b.hi[0] = b.lo[0] + h / 2; b.lo[2] = -h; b.hi[2] = -(b.lo[0] + b.hi[0]) / 2; o.push_back(b); } return o;
}
static Plan Layout(const PlanSet& s) {
    Plan P; P.concrete = P.usd = P.heavy = 0; P.heaviest = 0; char b[160]; const double z0 = PLAN_AHEAD;
    auto step = [&](const char* t) { P.steps.push_back(t); return (int)P.steps.size() - 1; };
    auto put = [&](const char* id, double x, double y, double z, double yaw, int st) { const PlanPart* q = planPart(id); if (!q) return; PlanPiece p; p.part = q; p.p[0] = x; p.p[1] = y; p.p[2] = z; p.yaw = (float)yaw; p.step = st; P.pieces.push_back(p); P.usd += q->usd; if (q->kg > P.heavy) P.heavy = q->kg, P.heaviest = q; };
    auto box = [&](double x0, double x1, double za, double zb) { const double c[5][2] = { { x0, za }, { x1, za }, { x1, zb }, { x0, zb }, { x0, za } }; for (int k = 0; k < 4; k++) P.lines.push_back(PlanLine{ { c[k][0], c[k][1] }, { c[k + 1][0], c[k + 1][1] } }); };
    if (s.type == 0) {                                         // heights from the anchor plates: the top of the concrete
        const int nx = s.a, nz = s.b; const bool sm = s.small != 0, cut = s.cut && nx > 1 && nz > 1; const double D = sm ? 4 : 8, x0 = -D / 2 * nx, H = PLAN_PI / 2, Q = PLAN_PI / 4; auto X = [&](double k) { return x0 + D * k; }; auto Z = [&](double k) { return z0 + D * k; };
        auto pc = [&](const char* big, const char* little) { return sm ? little : big; };
        auto cutBay = [&](int i, int j) { return cut && (i == 0 || i == nx - 1) && (j == 0 || j == nz - 1); };      // half a bay, its right angle toward the middle of the building
        auto turnOf = [&](int i, int j) { return i == 0 ? (j == 0 ? PLAN_PI : -H) : j == 0 ? H : 0.0; }; auto slant = [&](int i, int j) { return (i == 0) == (j == 0) ? -Q : Q; };      // of the 45 degree beam; a wall is turned the other way
        auto col = [&](int i, int j) { return !(cut && (i == 0 || i == nx) && (j == 0 || j == nz)); };
        auto alongZ = [&](int i, int j) { return !(cut && (i == 0 || i == nx) && (j == 0 || j == nz - 1)); }; auto alongX = [&](int i, int j) { return !(cut && (j == 0 || j == nz) && (i == 0 || i == nx - 1)); };
        int si = -1, sj = -1; bool sx = false;                 // where the stair goes: a whole bay; of the small ones two in a row
        for (int i = 0; i < nx && si < 0; i++) for (int j = 0; j < nz && si < 0; j++) { if (cutBay(i, j)) continue; if (!sm) si = i, sj = j; else if (j + 1 < nz && !cutBay(i, j + 1)) si = i, sj = j; else if (i + 1 < nx && !cutBay(i + 1, j)) si = i, sj = j, sx = true; }
        int st = step(s.base ? "Ready-made bays" : "Anchor plates"); if (s.base) { for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) if (cutBay(i, j)) put(pc("stl_m_slab_c", "stl_m_slab_c4"), X(i + .5), -0.55, Z(j + .5), turnOf(i, j), st); else put(pc("stl_m_slab", "stl_m_slab_q"), X(i + .5), -0.55, Z(j + .5), 0, st); } else for (int i = 0; i <= nx; i++) for (int j = 0; j <= nz; j++) if (col(i, j)) put("stl_m_plate", X(i), 0, Z(j), 0, st);
        for (int f = 0; f < s.c; f++) {
            const double y = PLAN_STOREY * f; const bool top = f == s.c - 1; auto name = [&](const char* t) { if (s.c == 1) return std::string(t); snprintf(b, sizeof b, "%s, floor %d", t, f + 1); return std::string(b); }; const bool stair = !top && si >= 0;
            st = step(name("Columns").c_str()); for (int i = 0; i <= nx; i++) for (int j = 0; j <= nz; j++) if (col(i, j)) put("stl_m_col", X(i), y - 0.25, Z(j), 0, st);
            const bool two = stair && sm;                      // the opening takes two small bays: no beam between them
            st = step(name("Beams").c_str()); for (int i = 0; i <= nx; i++) for (int j = 0; j < nz; j++) if (alongZ(i, j) && !(two && sx && i == si + 1 && j == sj)) put(pc("stl_m_beam", "stl_m_beam4"), X(i), y + 4.255, Z(j + .5), 0, st); for (int i = 0; i < nx; i++) for (int j = 0; j <= nz; j++) if (alongX(i, j) && !(two && !sx && i == si && j == sj + 1)) put(pc("stl_m_beam", "stl_m_beam4"), X(i + .5), y + 4.255, Z(j), H, st);
            for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) if (cutBay(i, j)) put(pc("stl_m_beam_d", "stl_m_beam_d4"), X(i + .5), y + 4.255, Z(j + .5), slant(i, j), st);
            st = step(top ? "Roof" : name("Floors above").c_str());
            for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) { if (cutBay(i, j)) put(top ? pc("stl_m_roof_c", "stl_m_roof_c4") : pc("stl_m_deck_c", "stl_m_deck_c4"), X(i + .5), y + 4.755, Z(j + .5), turnOf(i, j), st); else if (stair && i == si && j == sj) { if (sm) put("stl_m_open4", X(i + (sx ? 1 : .5)), y + 4.755, Z(j + (sx ? .5 : 1)), sx ? H : 0, st); else put("stl_m_open", X(i + .5), y + 4.755, Z(j + .5), 0, st); } else if (two && i == si + (sx ? 1 : 0) && j == sj + (sx ? 0 : 1)) continue; else put(top ? pc("stl_m_roof", "stl_m_roof_q") : pc("stl_m_deck", "stl_m_deck_q"), X(i + .5), y + 4.755, Z(j + .5), 0, st); }
            if (stair) { st = step(name("Stair").c_str()); if (!sm) put("stl_m_stair", X(si + .5) + 1.9, y, Z(sj + .5), 0, st); else if (sx) put("stl_m_stair", X(si + 1), y, Z(sj + .5) - 0.5, H, st); else put("stl_m_stair", X(si + .5) + 0.5, y, Z(sj + 1), 0, st); }
        }
        if (s.walls) {                                         // the way in is in front; with a front cut away, in the side; with nothing but cut corners the first one stays open
            const bool front = !cut || nx > 2, side = !front && nz > 2; const char *const W = pc("stl_m_wall", "stl_m_wall4"), *const V = pc("stl_m_win", "stl_m_win4"), *const G = pc("stl_m_gate", "stl_m_door4"); st = step(sm ? "Walls and door" : front || side ? "Walls and truck door" : "Walls");
            for (int f = 0; f < s.c; f++) { const double y = PLAN_STOREY * f + 0.01; for (int i = 0; i < nx; i++) { if (alongX(i, 0)) put(f == 0 && i == nx / 2 && front ? G : W, X(i + .5), y, Z(0), 0, st); if (alongX(i, nz)) put(f ? V : W, X(i + .5), y, Z(nz), 0, st); } for (int j = 0; j < nz; j++) { if (alongZ(0, j)) put(f == 0 && side && j == nz / 2 ? G : f ? V : W, X(0), y, Z(j + .5), H, st); if (alongZ(nx, j)) put(f ? V : W, X(nx), y, Z(j + .5), H, st); }
                for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) if (cutBay(i, j) && !(f == 0 && !front && !side && i == 0 && j == 0)) put(f ? pc("stl_m_win_d", "stl_m_win_d4") : pc("stl_m_wall_d", "stl_m_wall_d4"), X(i + .5), y, Z(j + .5), -slant(i, j), st); }
        }
        P.x0 = X(0); P.x1 = X(nx); P.z0 = Z(0); P.z1 = Z(nz); const double w = D * nx + 1, d = D * nz + 1, k = D + 0.2929; if (!s.base) { P.concrete = (w * d - (cut ? 2 * k * k : 0)) * 0.2; snprintf(b, sizeof b, cut ? "Level floor %.1f x %.1f m with its corners cut, 20 cm" : "Level floor %.1f x %.1f m, 20 cm", w, d); P.pour = b; if (!cut) P.forms = planForms((int)w, (int)d); }
        if (!cut) box(P.x0 - .5, P.x1 + .5, P.z0 - .5, P.z1 + .5); else { const double a = P.x0 - .5, c = P.x1 + .5, e = P.z0 - .5, g = P.z1 + .5, q[9][2] = { { a + k, e }, { c - k, e }, { c, e + k }, { c, g - k }, { c - k, g }, { a + k, g }, { a, g - k }, { a, e + k }, { a + k, e } }; for (int j = 0; j < 8; j++) if (hypot(q[j + 1][0] - q[j][0], q[j + 1][1] - q[j][1]) > 0.3) P.lines.push_back(PlanLine{ { q[j][0], q[j][1] }, { q[j + 1][0], q[j + 1][1] } }); }
        for (int i = 0; i <= nx; i++) for (int j = 0; j <= nz; j++) if (col(i, j) && (!i || !j || i == nx || j == nz)) P.cones.push_back({ X(i) + (i == 0 ? -1.6 : i == nx ? 1.6 : 0), Z(j) + (j == 0 ? -1.6 : j == nz ? 1.6 : 0) });
        snprintf(b, sizeof b, "Building %d x %d m", (int)D * nx, (int)D * nz); P.title = b; if (cut) P.title += ", cut corners"; if (s.c > 1) { snprintf(b, sizeof b, ", %d floors", s.c); P.title += b; }
    } else if (s.type == 1) {
        const double d = s.base ? 0 : -0.276; const int n = s.a; int st = step(s.base ? "Column bases" : "Hall anchor plates"); for (int j = 0; j <= n; j++) put(s.base ? "stl_base" : "stl_an_c", 0, 0, z0 + 6 * j, 0, st);
        const double mid = z0 + 3.0 * n; const char* const M[4] = { 0, "stl_mill", "stl_fab", "stl_press" }; const char* const Fr[4] = { 0, "stl_mill_f", 0, "stl_press_f" }; const char* const Fp[4] = { 0, "stl_an_w", "stl_an_w", "stl_an_l" };
        if (s.c && (!s.base || Fr[s.c])) { put(s.base ? Fr[s.c] : Fp[s.c], 0, 0, mid, 0, step("Machine foundation")); put(M[s.c], 0, s.base ? 0.3 : 0.03, mid, 0, step("Machine, before the roof")); }
        st = step("Columns"); for (int j = 0; j <= n; j++) put("stl_colm", 7, 0.3 + d, z0 + 6 * j, 0, st), put("stl_colm", -7, 0.3 + d, z0 + 6 * j, PLAN_PI, st);
        st = step("Roof trusses"); for (int j = 0; j <= n; j++) put("stl_truss", 0, 10.305 + d, z0 + 6 * j, 0, st);
        st = step("Eave beams"); for (int j = 0; j < n; j++) for (int g = -1; g < 2; g += 2) put("stl_eave", 7.45 * g, 9.605 + d, z0 + 6 * j + 3, 0, st);
        st = step("Roof panels"); for (int j = 0; j < n; j++) for (int g = -1; g < 2; g += 2) put("stl_roof", 3.7 * g, 10.8371 + d, z0 + 6 * j + 3, g > 0 ? 0 : PLAN_PI, st);
        if (s.walls) { st = step("Walls, front open"); for (int r = 0; r < 3; r++) { const double y = 0.36 + 2.98 * r + d; for (int j = 0; j < n; j++) for (int g = -1; g < 2; g += 2) put("stl_wall_side", 7.34 * g, y, z0 + 6 * j + 3, g * PLAN_PI / 2, st); put("stl_wall_end", 0, y, z0 + 6 * n + 0.34, 0, st); } put("stl_gable", 0, 9.34 + d, z0 + 6 * n + 0.41, 0, st); }
        P.x0 = -7.5; P.x1 = 7.5; P.z0 = z0; P.z1 = z0 + 6 * n; const double l = 6 * n + 2; if (!s.base) { P.concrete = 16 * l * 0.2; snprintf(b, sizeof b, "Level floor 16 x %.0f m, 20 cm", l); P.pour = b; P.forms = planForms(16, (int)l); }
        box(-8, 8, P.z0 - 1, P.z1 + 1); for (int j = 0; j <= n; j++) for (int g = -1; g < 2; g += 2) P.cones.push_back({ 9.2 * g, z0 + 6 * j });
        static const char* const WITH[4] = { "", " for a steelworks", " for a workshop", " for a coal press" }; snprintf(b, sizeof b, "Hall 14 x %d m%s", 6 * n, WITH[s.c]); P.title = b;
    } else if (s.type == 3) {                                  // a plant: everything lies written down
        const PlantKind& k = PLANTKINDS[s.a - 1]; for (int j = 0; j < 9 && k.steps[j]; j++) step(k.steps[j]); double lo[2] = { 1e9, 1e9 }, hi[2] = { -1e9, -1e9 };
        for (int j = k.first; j < k.first + k.n; j++) { const PlantPiece& q = PLANTPIECES[j]; if (q.extra && !s.b) continue; const PlanPart* pp = planPart(q.id); if (!pp) continue; put(q.id, q.p[0], q.p[1], q.p[2], q.yaw, q.step);
            for (int c = 0; c < 4; c++) { const double x = c & 1 ? pp->hi[0] : pp->lo[0], z = c & 2 ? pp->hi[2] : pp->lo[2], C = cos(q.yaw), S = sin(q.yaw), w[2] = { q.p[0] + x * C + z * S, q.p[2] - x * S + z * C }; for (int a = 0; a < 2; a++) lo[a] = std::min(lo[a], w[a]), hi[a] = std::max(hi[a], w[a]); } }
        P.x0 = lo[0]; P.x1 = hi[0]; P.z0 = lo[1]; P.z1 = hi[1]; box(P.x0, P.x1, P.z0, P.z1); for (double x : { P.x0, P.x1 }) for (double z : { P.z0, P.z1 }) P.cones.push_back({ x, z }); P.title = k.name; if (s.b) P.title += std::string(", ") + (*k.choice == 'G' ? "with an office" : "runs by itself");
    } else {
        static const int LEN[3] = { 6, 12, 24 }; const int L = LEN[s.b], n = s.a; const bool wide = s.c == 0, rail = s.base && planPart("stl_slab_r"); const double total = L * n;
        int st = step("Bearing plates on your piers"); for (int k = 0; k <= n; k++) put(wide ? "stl_embed" : "stl_embed2", 0, 0, z0 + L * k, 0, st);
        st = step("Girders"); for (int k = 0; k < n; k++) for (double x : wide ? std::vector<double>{ -4.5, -1.5, 1.5, 4.5 } : std::vector<double>{ -1.8, 1.8 }) put(s.b == 0 ? "stl_girder_s" : s.b == 1 ? "stl_girder" : "stl_girder_t", x, 0.03, z0 + L * (k + .5), 0, st);
        st = step(rail ? "Rail decks" : "Deck slabs"); for (double z = 1.5; z < total; z += 3) put(wide ? rail ? "stl_slab_r" : "stl_slab" : rail ? "stl_slab2_r" : "stl_slab2", 0, 0.835, z0 + z, 0, st);
        if (s.walls) { st = step("Guard rails"); const double r = L == 6 ? 6 : 12; for (double z = r / 2; z < total; z += r) for (int g = -1; g < 2; g += 2) put(L == 6 ? "stl_rail_s" : "stl_rail", (wide ? 5.8 : 2.8) * g, 1.09, z0 + z, 0, st); }
        const double w = wide ? 5.3 : 2.4; P.x0 = wide ? -6 : -3; P.x1 = -P.x0; P.z0 = z0; P.z1 = z0 + total; P.concrete = (n + 1) * 2 * w * 1.2; snprintf(b, sizeof b, "%d piers %.1f x 1.2 m, tops %.2f m below the road", n + 1, 2 * w, rail ? 1.28 : 1.06); P.pour = b;
        for (int k = 0; k <= n; k++) box(-w, w, z0 + L * k - .6, z0 + L * k + .6); P.lines.push_back(PlanLine{ { 0, z0 + .6 }, { 0, P.z1 - .6 } }); for (int k = 0; k <= n; k++) for (int g = -1; g < 2; g += 2) P.cones.push_back({ (w + 1.2) * g, z0 + L * k });
        snprintf(b, sizeof b, "%s bridge %d m, %s", rail ? "Rail" : "Road", (int)total, wide ? "12 m wide" : "6 m wide"); P.title = b;
    }
    return P;
}
