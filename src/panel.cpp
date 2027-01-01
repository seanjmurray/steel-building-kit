#include "panel.h"
#include "paper.h"
#include <array>
#include <functional>
#include "plan_layout.h"
#include "light.h"
#include "guide.h"
#include "grid_slots.h"
#include <string.h>
#include <algorithm>
using namespace paper;
static float X0;
static bool fits(float w) { return ImGui::GetCursorPosX() + w <= ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x; }
// buttons one after another, on as many rows as they need
struct Row { bool first = true; bool Add(const char* t, bool on = false, float w = 0) { const float bw = w > 0 ? w : ButtonW(t); if (!first) { ImGui::SameLine(0, 5 * S()); if (!fits(bw)) ImGui::NewLine(); } first = false; return Button(t, ImVec2(bw, 0), on); } };
static std::string shown(const std::string& t) { std::string o; for (char c : t) { bool live = false; for (auto& l : LIVE) if (l.c == c) o += std::string("[") + l.what + "]", live = true; if (!live) o += c; } return o; }
static void put(std::string& t, char c, size_t most) { if (t.size() < most) t += c; }
// the lines as they stand; the one that is written to is marked. Click another to write there
static void Lines(PanelView& v, std::vector<std::string>& f, size_t from, size_t n, size_t most) {
    for (size_t k = 0; k < n; k++) {
        ImGui::PushID((int)k); const float h = RowH() * 1.15f, w = ImGui::GetContentRegionAvail().x; const ImVec2 a = ImGui::GetCursorScreenPos(), b(a.x + w, a.y + h); if (ImGui::InvisibleButton("##l", ImVec2(w, h))) v.line = (int)k;
        ImDrawList* d = ImGui::GetWindowDrawList(); d->AddRectFilled(a, b, IM_COL32(22, 24, 27, 255)); if (v.line == (int)k) d->AddRect(a, b, kRed, 0, 0, 3 * S());
        { Font f_(fMonoBold, 22); std::string t = shown(f[from + k]); if (v.line == (int)k && fmod(ImGui::GetTime(), 1.0) < 0.6) t += "_"; d->AddText(ImVec2(a.x + 10 * S(), a.y + (h - ImGui::GetTextLineHeight()) / 2), IM_COL32(255, 176, 40, 255), t.c_str()); }
        ImGui::PopID(); }
    std::string& t = f[from + std::min((size_t)std::max(0, v.line), n - 1)]; char left[40]; snprintf(left, sizeof left, "Letters (%d left)", (int)(most - std::min(most, t.size()))); Sub(left);
    static const char* const KEYS[4] = { "1234567890", "ABCDEFGHIJKLM", "NOPQRSTUVWXYZ", ".:!?-+/%'<>=" };
    const float w = floorf((ImGui::GetContentRegionAvail().x - 12 * 4 * S()) / 13);
    for (auto row : KEYS) { for (const char* c = row; *c; c++) { char q[2] = { *c, 0 }; if (c != row) ImGui::SameLine(0, 4 * S()); if (Button(q, ImVec2(w, 0), false, 15)) put(t, *c, most), v.changed = true; } ImGui::Dummy(ImVec2(1, S())); }
    Row r; if (r.Add("Space", false, 120 * S())) put(t, ' ', most), v.changed = true; if (r.Add("Back")) { if (!t.empty()) t.pop_back(); v.changed = true; } if (r.Add("Clear line")) t.clear(), v.changed = true;
}
// ---- a site plan: the choices, a drawing that turns, what it takes
static std::string money(double v) { char b[32]; snprintf(b, sizeof b, "%.0f", v); std::string s = b; for (int k = (int)s.size() - 3; k > 0; k -= 3) s.insert(k, ","); return "$" + s; }
static void PlanDrawing(const Plan& P, const std::string& done, float h) {
    const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x; ImGui::Dummy(ImVec2(w, h)); ImDrawList* d = ImGui::GetWindowDrawList(); d->AddRectFilled(a, ImVec2(a.x + w, a.y + h), IM_COL32(24, 52, 86, 255)); d->PushClipRect(a, ImVec2(a.x + w, a.y + h), true);
    for (float x = 0; x < w; x += 20 * S()) d->AddLine(ImVec2(a.x + x, a.y), ImVec2(a.x + x, a.y + h), IM_COL32(255, 255, 255, 14)); for (float y = 0; y < h; y += 20 * S()) d->AddLine(ImVec2(a.x, a.y + y), ImVec2(a.x + w, a.y + y), IM_COL32(255, 255, 255, 14));
    const double t = 0.75 + 0.35 * sin(ImGui::GetTime() * 0.35), C = cos(t), Sn = sin(t), tilt = 0.45, ct = cos(tilt), st = sin(tilt), cx = (P.x0 + P.x1) / 2, cz = (P.z0 + P.z1) / 2; double top = 1; for (auto& p : P.pieces) top = std::max(top, p.p[1] + p.part->hi[1]);
    const double R = hypot(P.x1 - P.x0, P.z1 - P.z0) / 2 + 1.5, sc = std::min((w - 16) / (2 * R), (h - 16) / (2 * R * st + top * ct + 0.5)); const float ox = a.x + w / 2, oy = a.y + h - 8 - (float)(R * st * sc);
    auto at = [&](const double* q, double* depth) { const double x = q[0] - cx, z = q[2] - cz, u = x * C - z * Sn, v = x * Sn + z * C; if (depth) *depth = v * ct - q[1] * st; return ImVec2(ox + (float)(u * sc), oy + (float)((v * st - q[1] * ct) * sc)); };
    for (auto& l : P.lines) { const double p[3] = { l.a[0], 0, l.a[1] }, q[3] = { l.b[0], 0, l.b[1] }; d->AddLine(at(p, 0), at(q, 0), IM_COL32(255, 255, 255, 120), S()); }
    int next = -1; for (size_t k = 0; k < P.pieces.size(); k++) if (!(k < done.size() && done[k])) { next = P.pieces[k].step; break; }
    struct Face { double depth; ImVec2 p[4]; ImU32 fill, edge; }; std::vector<Face> F;
    for (size_t k = 0; k < P.pieces.size(); k++) {
        const PlanPiece& p = P.pieces[k]; const bool on = k < done.size() && done[k], nx = !on && p.step == next; const double c = cos(p.yaw), s = sin(p.yaw); for (auto& pb : planBoxes(*p.part)) { double w8[8][3]; for (int j = 0; j < 8; j++) { const double x = j & 1 ? pb.hi[0] : pb.lo[0], y = j & 2 ? pb.hi[1] : pb.lo[1], z = j & 4 ? pb.hi[2] : pb.lo[2]; w8[j][0] = p.p[0] + x * c + z * s; w8[j][1] = p.p[1] + y; w8[j][2] = p.p[2] - x * s + z * c; }
        static const int Q[6][4] = { { 0, 1, 3, 2 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 3, 7, 5 } }; const int rgb[3] = { on ? 96 : nx ? 255 : 150, on ? 200 : nx ? 180 : 190, on ? 120 : nx ? 50 : 225 };
        for (int f = 0; f < 6; f++) { Face q; q.depth = 0; double m = 0, z; for (int j = 0; j < 4; j++) { q.p[j] = at(w8[Q[f][j]], &z); m += z / 4; } q.depth = m; const float light = f == 3 ? 1.0f : f < 2 ? 0.72f : f == 2 ? 0.5f : 0.86f; const int al = on ? 235 : nx ? 150 : 46; q.fill = IM_COL32((int)(rgb[0] * light), (int)(rgb[1] * light), (int)(rgb[2] * light), al); q.edge = IM_COL32(rgb[0], rgb[1], rgb[2], on ? 90 : nx ? 230 : 150); F.push_back(q); } }
    }
    std::sort(F.begin(), F.end(), [](const Face& x, const Face& y) { return x.depth < y.depth; }); for (auto& f : F) { d->AddQuadFilled(f.p[0], f.p[1], f.p[2], f.p[3], f.fill); d->AddQuad(f.p[0], f.p[1], f.p[2], f.p[3], f.edge, 1.0f); }
    { Font f_(fLabel, 15); d->AddText(ImVec2(a.x + 9 * S(), a.y + 7 * S()), IM_COL32(255, 255, 255, 235), P.title.c_str()); } d->PopClipRect();
}
static void PlanPage(PanelView& v) {
    PlanSet s = PlanOf(Fields(v.payload, 10)); const PlanSet was = s; int id = 0; const bool rails = planPart("stl_slab_r") != 0;
    auto pick = [&](const char* label, int* at, std::initializer_list<const char*> names, int from) { ImGui::PushID(id++); const ImVec2 p = ImGui::GetCursorScreenPos(); { Font f(fLabel, 15); ImGui::GetWindowDrawList()->AddText(ImVec2(p.x, p.y + 5 * S()), kInk, label); } ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 118 * S()); Row r; int k = from; for (auto n : names) { if (r.Add(n, *at == k)) *at = k; k++; } ImGui::PopID(); };
    { Row r; struct Ready { const char* name; PlanSet s; }; static const Ready R[] = { { "Shop", { 0, 1, 1, 1, 0, 1, 1, 1 } }, { "Two floors", { 0, 2, 2, 2, 0, 1, 1, 1 } }, { "Cut corners", { 0, 3, 3, 2, 0, 1, 1, 1, 1, 0 } }, { "Site office", { 0, 3, 2, 1, 0, 1, 1, 1, 0, 1 } }, { "Steelworks hall", { 1, 3, 1, 1, 0, 1, 1, 1 } }, { "Road bridge", { 2, 1, 2, 0, 0, 1, 1, 1 } }, { "Rail bridge", { 2, 1, 2, 1, 1, 1, 1, 1 } } }; ImGui::PushID("ready"); for (auto& q : R) if ((q.s.type != 2 || !q.s.base || rails) && r.Add(q.name)) { const int g = s.ghost, pt = s.paint; s = q.s; s.ghost = g; s.paint = pt; } ImGui::PopID(); }
    { Row r; ImGui::PushID("plants"); for (int k = 0; k < PLANTS_; k++) if (r.Add(PLANTKINDS[k].name, s.type == 3 && s.a == k + 1)) s = PlanSet{ 3, k + 1, *PLANTKINDS[k].choice ? 1 : 0, 0, 1, 0, s.ghost, s.paint, 0, 0 }; ImGui::PopID(); }
    ImGui::Dummy(ImVec2(1, 2 * S())); int t = s.type; pick("Your own", &t, { "Building", "Hall 14 m", "Bridge" }, 0); if (t != s.type) { const PlanSet q[3] = { { 0, 2, 1, 1, 0, 1, s.ghost, s.paint }, { 1, 3, 1, 0, 0, 1, s.ghost, s.paint }, { 2, 1, 1, 0, 0, 1, s.ghost, s.paint } }; s = q[t]; }
    if (s.type == 0) { pick("Size of a bay", &s.small, { "8 x 8 m", "4 x 4 m" }, 0); pick("Bays across", &s.a, { "1", "2", "3", "4" }, 1); pick("Bays deep", &s.b, { "1", "2", "3", "4" }, 1); pick("Floors", &s.c, { "1", "2", "3" }, 1); pick("Corners", &s.cut, { "Square", "Cut at 45 degrees" }, 0); pick("Foundation", &s.base, { "Pour it", "Ready-made" }, 0); pick("Walls", &s.walls, { "No", "Yes" }, 0);
        if (s.cut) s.a = std::max(2, s.a), s.b = std::max(2, s.b); if (s.cut && s.c > 1 && s.a < 3 && s.b < (s.small ? 4 : 3)) s.a = 3; if (s.cut && s.small && s.c > 1 && s.a == 3 && s.b == 2) s.b = 3; if (s.small && s.c > 1 && s.a == 1 && s.b == 1) s.b = 2; }      // room for the stair
    else if (s.type == 1) { pick("Bays of 6 m", &s.a, { "1", "2", "3", "4", "5", "6", "7", "8" }, 1); pick("Built for", &s.c, { "Anything", "Steelworks", "Workshop", "Coal press" }, 0); pick("Foundation", &s.base, { "Pour it", "Ready-made" }, 0); pick("Walls", &s.walls, { "No", "Yes" }, 0); }
    else if (s.type == 3) { const PlantKind& k = PLANTKINDS[s.a - 1]; if (*k.choice) pick(k.choice, &s.b, { "No", "Yes" }, 0); Note(*k.choice == 'R' ? (std::string(k.note) + " Runs by itself: with generators and a grid office. No: it needs your line.").c_str() : *k.choice ? (std::string(k.note) + " The office is where you are paid; one on your line is enough.").c_str() : k.note); }
    else { pick("Span", &s.b, { "6 m", "12 m", "24 m" }, 0); pick("How many", &s.a, { "1", "2", "3", "4" }, 1); pick("Width", &s.c, { "12 m", "6 m" }, 0); if (rails) pick("For", &s.base, { "Road", "Rail" }, 0); pick("Guard rails", &s.walls, { "No", "Yes" }, 0); }
    if (s.type == 1 && s.c == 1 && s.a < 2) s.a = 2; if (s.type == 1 && s.c >= 2 && s.a < 2) s.a = 2; if (s.type == 1 && s.c == 2 && s.base) s.base = 0;
    const Plan P = Layout(s); const std::string none; const std::string& done = v.doneFor == PlanText(s) ? v.done : none; ImGui::Dummy(ImVec2(1, 4 * S())); PlanDrawing(P, done, 215 * S()); ImGui::Dummy(ImVec2(1, 2 * S()));
    struct Item { const PlanPart* p; int of, got; }; std::vector<Item> L; double left = 0; for (size_t k = 0; k < P.pieces.size(); k++) { const bool on = k < done.size() && done[k]; Item* q = 0; for (auto& i : L) if (i.p == P.pieces[k].part) q = &i; if (!q) { L.push_back(Item{ P.pieces[k].part, 0, 0 }); q = &L.back(); } q->of++; q->got += on; if (!on) left += P.pieces[k].part->usd; }
    const float full = ImGui::GetContentRegionAvail().x, colW = full / 2, x0 = ImGui::GetCursorPosX(); const float rh = 19 * S(); const ImVec2 o = ImGui::GetCursorScreenPos(); const int rows = ((int)L.size() + 1) / 2; ImDrawList* d = ImGui::GetWindowDrawList(); (void)x0;
    for (int k = 0; k < (int)L.size(); k++) { const Item& i = L[k]; const ImVec2 p(o.x + (k / rows) * colW, o.y + (k % rows) * rh); char b[24]; snprintf(b, sizeof b, "%d/%d", i.got, i.of); auto st = v.stock.find(i.p->id); { Font f(fMonoBold, 14); d->AddText(p, i.got == i.of ? IM_COL32(50, 120, 60, 255) : kInk, b); } Font f(fLabel, 13.5f); std::string n = i.p->name; if (st != v.stock.end()) n += " (" + std::to_string(st->second) + " ready)"; while (n.size() > 4 && ImGui::CalcTextSize(n.c_str()).x > colW - 56 * S()) n.resize(n.size() - 1); d->AddText(ImVec2(p.x + 48 * S(), p.y), kInk, n.c_str()); }
    ImGui::Dummy(ImVec2(full, rows * rh + 2 * S())); std::string sum = (left > 0 ? "Still to buy: " + money(left) + "." : std::string("Everything stands.")); char b[200]; if (P.heaviest) { snprintf(b, sizeof b, " Heaviest lift: %.1f t, %s.", P.heavy / 1000, P.heaviest->name); sum += b; } Note(sum.c_str());
    if (P.concrete > 0) { if (s.type == 2) snprintf(b, sizeof b, "Pour: %s. %.0f m3 for each metre of height.", P.pour.c_str(), P.concrete); else snprintf(b, sizeof b, "Pour: %s. %.0f m3, %d mixer trucks.", P.pour.c_str(), P.concrete, (int)ceil(P.concrete / 8)); Note(b); if (!P.forms.empty()) Note(("Boards round it: " + P.forms + ".").c_str()); }
    ImGui::Dummy(ImVec2(1, 2 * S())); pick("In build view", &s.ghost, { "Off", "Next step", "All of it" }, 0); pick("Paint, cones", &s.paint, { "Off", "On" }, 0);
    if (PlanText(s) != PlanText(was)) v.payload = PlanText(s), v.changed = true;
}
// ---- the site guide
static void GuideDrawing(const GuideChapter& G, const std::string& marks, size_t from, float h) {
    const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x; ImGui::Dummy(ImVec2(w, h)); ImDrawList* d = ImGui::GetWindowDrawList(); d->AddRectFilled(a, ImVec2(a.x + w, a.y + h), IM_COL32(24, 52, 86, 255)); d->PushClipRect(a, ImVec2(a.x + w, a.y + h), true);
    for (float x = 0; x < w; x += 20 * S()) d->AddLine(ImVec2(a.x + x, a.y), ImVec2(a.x + x, a.y + h), IM_COL32(255, 255, 255, 14)); for (float y = 0; y < h; y += 20 * S()) d->AddLine(ImVec2(a.x, a.y + y), ImVec2(a.x + w, a.y + y), IM_COL32(255, 255, 255, 14));
    struct At { double p[3], yaw; }; std::vector<At> P(G.scene.size()); auto world = [](const At& o, const double* q, double* r) { const double c = cos(o.yaw), s = sin(o.yaw); r[0] = o.p[0] + q[0] * c + q[2] * s; r[1] = o.p[1] + q[1]; r[2] = o.p[2] - q[0] * s + q[2] * c; };
    for (size_t k = 0; k < G.scene.size(); k++) { const GuidePiece& g = G.scene[k]; At& o = P[k]; o = At{ { g.x, g.y, g.z }, g.yaw }; if (g.host < 0) continue; int nth = g.nth; for (auto& pl : PLACES) if (!strcmp(pl.piece, g.id) && !strcmp(pl.host, G.scene[g.host].id) && nth-- == 0) { world(P[g.host], pl.p, o.p); o.yaw = P[g.host].yaw + pl.yaw; break; } }
    struct Box { double c[8][3]; int step; }; std::vector<Box> B; double lo[3] = { 1e9, 1e9, 1e9 }, hi[3] = { -1e9, -1e9, -1e9 };
    for (size_t k = 0; k < P.size(); k++) for (auto& s : SHAPES) if (!strcmp(s.id, G.scene[k].id)) for (int j = 0; j < s.n; j++) { const HugBox& b = HUGS[s.first + j]; Box x; x.step = G.scene[k].step; for (int c = 0; c < 8; c++) { const double q[3] = { c & 1 ? b.hi[0] : b.lo[0], c & 2 ? b.hi[1] : b.lo[1], c & 4 ? b.hi[2] : b.lo[2] }; world(P[k], q, x.c[c]); for (int i = 0; i < 3; i++) lo[i] = std::min(lo[i], x.c[c][i]), hi[i] = std::max(hi[i], x.c[c][i]); } B.push_back(x); }
    if (B.empty()) { d->PopClipRect(); return; } lo[1] = std::min(lo[1], 0.0);
    int next = -1; for (size_t k = 0; k < G.steps.size(); k++) if (from + k < marks.size() && marks[from + k] != '1') { bool any = false; for (auto& g : G.scene) any |= g.step == (int)k; if (any) { next = (int)k; break; } }
    const double t = 0.7 + 0.45 * sin(ImGui::GetTime() * 0.3), C = cos(t), Sn = sin(t), tilt = 0.42, ct = cos(tilt), st = sin(tilt), cx = (lo[0] + hi[0]) / 2, cz = (lo[2] + hi[2]) / 2; double u0 = 1e9, u1 = -1e9, v0 = 1e9, v1 = -1e9;
    auto flat = [&](const double* q, double* dep, double* u_, double* v_) { const double x = q[0] - cx, z = q[2] - cz; *u_ = x * C - z * Sn; const double v = x * Sn + z * C; *v_ = v * st - q[1] * ct; *dep = v * ct + q[1] * st; };
    for (auto& b : B) for (auto& c : b.c) { double u, v, e; flat(c, &e, &u, &v); u0 = std::min(u0, u); u1 = std::max(u1, u); v0 = std::min(v0, v); v1 = std::max(v1, v); }
    const double sc = std::min((w - 24) / std::max(1.0, u1 - u0), (h - 24) / std::max(1.0, v1 - v0)); auto at = [&](const double* q, double* dep) { double u, v; flat(q, dep, &u, &v); return ImVec2(a.x + w / 2 + (float)((u - (u0 + u1) / 2) * sc), a.y + h / 2 + (float)((v - (v0 + v1) / 2) * sc)); };
    struct Face { double depth; ImVec2 p[4]; ImU32 fill, edge; }; std::vector<Face> F; static const int Q[6][4] = { { 0, 1, 3, 2 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 3, 7, 5 } };
    for (auto& b : B) { const bool on = from + b.step < marks.size() && marks[from + b.step] == '1', nx = !on && b.step == next; const int rgb[3] = { on ? 96 : nx ? 255 : 150, on ? 200 : nx ? 180 : 190, on ? 120 : nx ? 50 : 225 };
        for (int f = 0; f < 6; f++) { Face q; double m = 0, z; for (int j = 0; j < 4; j++) { q.p[j] = at(b.c[Q[f][j]], &z); m += z / 4; } q.depth = m; const float area = (q.p[1].x - q.p[0].x) * (q.p[2].y - q.p[0].y) - (q.p[1].y - q.p[0].y) * (q.p[2].x - q.p[0].x); if (fabsf(area) < 0.3f) continue; const float light = f == 3 ? 1.0f : f < 2 ? 0.72f : f == 2 ? 0.5f : 0.86f; q.fill = IM_COL32((int)(rgb[0] * light), (int)(rgb[1] * light), (int)(rgb[2] * light), on ? 235 : nx ? 205 : 80); q.edge = IM_COL32(rgb[0], rgb[1], rgb[2], on ? 70 : nx ? 200 : 120); F.push_back(q); } }
    std::sort(F.begin(), F.end(), [](const Face& x, const Face& y) { return x.depth < y.depth; }); for (auto& f : F) { d->AddQuadFilled(f.p[0], f.p[1], f.p[2], f.p[3], f.fill); d->AddQuad(f.p[0], f.p[1], f.p[2], f.p[3], f.edge, 1.0f); }
    { Font f_(fLabel, 14); d->AddText(ImVec2(a.x + 9 * S(), a.y + 7 * S()), IM_COL32(255, 255, 255, 235), next >= 0 ? "Amber: your next step" : "All of it stands"); } d->PopClipRect();
}
static void GuidePage(PanelView& v) {
    const auto& G = Guide(); int at = std::max(0, std::min((int)G.size() - 1, atoi(v.payload.c_str()))); const float k = S(), listW = 178 * k; ImDrawList* d = ImGui::GetWindowDrawList(); std::vector<size_t> from; size_t n = 0; for (auto& c : G) from.push_back(n), n += c.steps.size();
    auto done = [&](size_t j) { return j < v.marks.size() && v.marks[j] == '1'; };
    ImGui::BeginGroup();
    for (int c = 0; c < (int)G.size(); c++) {
        ImGui::PushID(c); const ImVec2 p = ImGui::GetCursorScreenPos(); const float h = 27 * k; if (ImGui::InvisibleButton("##c", ImVec2(listW, h))) { v.payload = std::to_string(c); v.changed = true; at = c; } const bool hov = ImGui::IsItemHovered(); size_t got = 0; for (size_t s = 0; s < G[c].steps.size(); s++) got += done(from[c] + s); const bool all = got == G[c].steps.size();
        if (c == at) d->AddRectFilled(p, ImVec2(p.x + listW, p.y + h - 2 * k), kInk); else if (hov) d->AddRectFilled(p, ImVec2(p.x + listW, p.y + h - 2 * k), IM_COL32(42, 35, 22, 28));
        const ImU32 col = c == at ? IM_COL32(240, 228, 190, 255) : kInk; { Font f(c == at ? fBold : fLabel, 15); d->AddText(ImVec2(p.x + 8 * k, p.y + 4 * k), col, G[c].name); } char b[16]; snprintf(b, sizeof b, "%d/%d", (int)got, (int)G[c].steps.size()); Font f(fMonoBold, 12.5f); const float tw = ImGui::CalcTextSize(b).x; d->AddText(ImVec2(p.x + listW - tw - 7 * k, p.y + 6 * k), all ? (c == at ? IM_COL32(150, 220, 150, 255) : IM_COL32(50, 120, 60, 255)) : col, b); ImGui::PopID();
    }
    ImGui::EndGroup(); ImGui::SameLine(0, 16 * k); ImGui::BeginGroup(); const GuideChapter& C = G[at]; const float full = ImGui::GetContentRegionAvail().x;
    auto wrapped = [&](const std::string& t, float x, float width, ImU32 col, ImFont* font, float size) { Font f(font, size); const ImVec2 p = ImGui::GetCursorScreenPos(), z = ImGui::CalcTextSize(t.c_str(), nullptr, false, width); d->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(p.x + x, p.y), col, t.c_str(), nullptr, width); return z.y; };
    auto keyed = [&](const char* t) { std::string s = t; static const char* const K[5] = { "{N}", "{T}", "{>}", "{<}", "{M}" }; for (int j = 0; j < 5; j++) for (size_t q; (q = s.find(K[j])) != std::string::npos;) s.replace(q, 3, v.keys[j].empty() ? "?" : v.keys[j]); return s; };
    { const float h = wrapped(C.intro, 0, full, kInk, fLabel, 15.5f); ImGui::Dummy(ImVec2(full, h + 6 * k)); }
    if (!C.scene.empty()) { GuideDrawing(C, v.marks, from[at], 236 * k); ImGui::Dummy(ImVec2(full, 5 * k)); }
    for (size_t s = 0; s < C.steps.size(); s++) {
        ImGui::PushID((int)s + 100); const bool on = done(from[at] + s), byHand = !*C.steps[s].count; const ImVec2 p = ImGui::GetCursorScreenPos(); const float box = 17 * k, tx = 28 * k; const float h = wrapped(keyed(C.steps[s].text), tx, full - tx, on ? IM_COL32(70, 96, 62, 255) : kInk, fLabel, 14.5f);
        d->AddRect(ImVec2(p.x + 1, p.y + k), ImVec2(p.x + box, p.y + box), on ? IM_COL32(50, 120, 60, 255) : byHand ? kInk : kMuted, 0, 0, 1.8f * k); if (on) { d->AddLine(ImVec2(p.x + 4 * k, p.y + 9 * k), ImVec2(p.x + 8 * k, p.y + 13 * k), IM_COL32(50, 120, 60, 255), 2.6f * k); d->AddLine(ImVec2(p.x + 8 * k, p.y + 13 * k), ImVec2(p.x + 15 * k, p.y + 3 * k), IM_COL32(50, 120, 60, 255), 2.6f * k); }
        if (ImGui::InvisibleButton("##s", ImVec2(full, std::max(h, box) + 6 * k)) && byHand) v.hit = (int)(from[at] + s); if (byHand && ImGui::IsItemHovered()) d->AddRectFilled(ImVec2(p.x + 1, p.y + k), ImVec2(p.x + box, p.y + box), IM_COL32(42, 35, 22, 40)); ImGui::PopID();
    }
    Note("Steps tick themselves off when your site has them. Click the box of a step you have read."); { Row r; if (at > 0 && r.Add("Back")) v.payload = std::to_string(at - 1), v.changed = true; if (at + 1 < (int)G.size() && r.Add("Next chapter")) v.payload = std::to_string(at + 1), v.changed = true; }
    ImGui::EndGroup();
}
// ---- the menu: pages along the top
static void Told(const char* t, ImU32 col = kInk, float size = 15, bool bold = false) { Font f(bold ? fBold : fLabel, size); ImGui::PushTextWrapPos(0); ImGui::PushStyleColor(ImGuiCol_Text, col); ImGui::TextUnformatted(t); ImGui::PopStyleColor(); ImGui::PopTextWrapPos(); }
static void RuleLine() { const ImVec2 p = ImGui::GetCursorScreenPos(); ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x + ImGui::GetContentRegionAvail().x, p.y), IM_COL32(42, 35, 22, 60), 1); ImGui::Dummy(ImVec2(1, 4 * S())); }
static const ImU32 RED_ = IM_COL32(176, 44, 28, 255);
static void SitePage(Menu& m) {
    const float k = S(); Sub("Power and income"); for (auto& l : m.site) { const float x = ImGui::GetCursorPosX(); Told(l.first.c_str(), kInk, 15, true); ImGui::SameLine(x + 118 * k); Told(l.second.c_str()); }
    ImGui::Dummy(ImVec2(1, 4 * k)); Sub("Needs attention"); if (m.wrong.empty()) Told("Nothing. Everything is wired."); for (auto& w : m.wrong) Told(w.c_str(), RED_);
    ImGui::Dummy(ImVec2(1, 4 * k)); Sub("Site plans"); if (m.plans.empty()) Told("None yet. Set down a site plan board from the build menu to plan a building or a bridge."); int id = 0; for (auto& p : m.plans) { ImGui::PushID(id++); if (m.know && m.may >= 1) { if (Button("Open", ImVec2(82 * k, 0), false)) m.ask.push_back("p " + p.name); ImGui::SameLine(0, 6 * k); if (m.host && m.laying.empty()) { if (Button("Build it for me", ImVec2(150 * k, 0), false)) m.ask.push_back("l b " + p.name); ImGui::SameLine(0, 10 * k); } else ImGui::SameLine(0, 4 * k); } ImGui::BeginGroup(); Told(p.title.c_str(), kInk, 15, true); Told(p.state.c_str(), kMuted, 14); ImGui::EndGroup(); ImGui::PopID(); }
    if (!m.host) return; ImGui::Dummy(ImVec2(1, 4 * k)); Sub("Layouts");
    if (!m.laying.empty()) { if (Button("Stop", ImVec2(82 * k, 0), false)) m.ask.push_back("l x"); ImGui::SameLine(0, 10 * k); Told(m.laying.c_str(), kInk, 15, true); return; }
    if (Button("Save this site", ImVec2(170 * k, 0), false)) m.ask.push_back("l s"); Note("Writes everything that stands here to a text file in mods\\stl_layouts. Send it to anyone who has the kit.");
    int n = 0; for (auto& l : m.lays) { ImGui::PushID(1000 + n); ImGui::BeginGroup(); Told(l.name.c_str(), kInk, 15, true); Told(l.what.c_str(), kMuted, 14); ImGui::EndGroup(); char b[48]; if (l.big && !m.opti) Told("CZ Opti is not running here. This many pieces need it: it comes with the CZ Enhanced Pack", RED_, 14);
        if (l.shut) { ImGui::PopID(); n++; continue; }      // not on this map
        if (!l.parts.empty()) { Row r; if (r.Add("All of it")) { snprintf(b, sizeof b, "l p %d", n); m.ask.push_back(b); } if (l.small) { snprintf(b, sizeof b, "Small version, %d pieces", l.small); if (r.Add(b)) { snprintf(b, sizeof b, "l q %d -1", n); m.ask.push_back(b); } } Note("Or one part at a time. What stands already is left as it is."); Row q; for (int j = 0; j < (int)l.parts.size(); j++) { char t[80]; snprintf(t, sizeof t, "%s, %d", l.parts[j].first.c_str(), l.parts[j].second); if (q.Add(t)) { snprintf(b, sizeof b, "l q %d %d", n, j); m.ask.push_back(b); } } ImGui::PopID(); n++; continue; }
        if (Button("Build in its place", ImVec2(170 * k, 0), false)) { snprintf(b, sizeof b, "l p %d", n); m.ask.push_back(b); } ImGui::SameLine(0, 6 * k); if (Button("Build in front of me", ImVec2(190 * k, 0), false)) { snprintf(b, sizeof b, "l h %d", n); m.ask.push_back(b); } ImGui::PopID(); n++; }
}
static void CrewPage(Menu& m) {
    const float k = S(); if (!m.host) { Told(!m.know ? "No link to the host's game yet." : m.may >= 2 ? "You may bolt, unbolt and cut." : m.may ? "You may bolt, not unbolt or cut." : "The host has not given you a wrench yet."); Note("The host sets it for each player, on this page of the host's game."); return; }
    if (m.crew.empty()) { Told("The Steel Building Kit's code did not answer. See modloader.log."); return; } if (m.crew.size() == 1) { Told("Nobody else is here now."); ImGui::Dummy(ImVec2(1, 4 * k)); }
    int id = 0; for (auto& c : m.crew) { ImGui::PushID(id++); const float x = ImGui::GetCursorPosX(); const ImVec2 p = ImGui::GetCursorScreenPos(); std::string n = c.name; { Font f(fBold, 16); while (n.size() > 4 && ImGui::CalcTextSize(n.c_str()).x > 250 * k) n.pop_back(); ImGui::GetWindowDrawList()->AddText(ImVec2(p.x, p.y + 5 * k), kInk, n.c_str()); } ImGui::SetCursorPosX(x + 270 * k); Row r; static const char* const V[3] = { "Nothing", "Bolt only", "Bolt, unbolt, cut" }; for (int j = 0; j < 3; j++) if (r.Add(V[j], c.may == j) && c.may != j) { char b[48]; snprintf(b, sizeof b, "c %llu %d", c.id, j); m.ask.push_back(b); c.may = j; } if (!c.linked) Told("Not linked: they see no bolts and cannot bolt or cut. They need the same mods as you, with both code folders", RED_, 13.5f); else if (c.linked == 2) Told("Linked, but with another version of the kit. Both of you need the same one", RED_, 13.5f); ImGui::PopID(); RuleLine(); }
    Note("Cutting beams needs the third button: it takes bolts out. Everyone new counts for players you have not set yet. What you set for a player is kept for the next time.");
}
// one option: its name with what it means under it, and the choices to the right of both. Where that does not fit side by side, the words go under the choices
static void OptLine(const char* what, const char* help, const std::vector<std::string>& pick, const std::function<void()>& choices) {
    const float k = S(), avail = ImGui::GetContentRegionAvail().x, x = ImGui::GetCursorPosX(), y = ImGui::GetCursorPosY(); float hw, bw = -5 * k, hh; { Font f(fLabel, 13.5f); hw = ImGui::CalcTextSize(help).x; hh = ImGui::GetTextLineHeight(); } for (auto& p : pick) bw += ButtonW(p.c_str()) + 5 * k;
    const bool beside = hw <= 432 * k && 440 * k + bw <= avail; const ImVec2 p = ImGui::GetCursorScreenPos(); { Font f(fBold, 15); ImGui::GetWindowDrawList()->AddText(ImVec2(p.x, p.y + (beside ? 0 : 5 * k)), kInk, what); }
    if (beside) { Font f(fLabel, 13.5f); ImGui::GetWindowDrawList()->AddText(ImVec2(p.x, p.y + 19 * k), kMuted, help); } ImGui::SetCursorPosX(x + (beside ? 440 : 270) * k); if (beside) ImGui::SetCursorPosY(y + 3 * k); choices();
    if (!beside) Told(help, kMuted, 13.5f); else { const float end = y + 19 * k + hh + 3 * k; if (ImGui::GetCursorPosY() < end) { ImGui::SetCursorPosY(end - 1); ImGui::Dummy(ImVec2(1, 1)); } } RuleLine();
}
static void OptionPage(Menu& m) {
    // in groups, a few lines each: all of them in one page went out of the picture as soon as there was one more (31 Dec)
    static int grp = 0; static const char* const G_[3] = { "Building and bolts", "Power and work", "Sound" }; const bool all_ = !m.host;      // a guest has one page, of what is theirs to set: between lines that the host sets nobody found the sound (1 Jan)
    if (all_) Told("These are yours and change nothing for the others. What counts for the whole site is set by the host."); else { Row r; for (int j = 0; j < 3; j++) if (r.Add(G_[j], grp == j)) grp = j; } ImGui::Dummy(ImVec2(1, 4 * S())); RuleLine();
    const float k = S(); auto cards_ = [&] { if (m.cards >= 0) OptLine("Build cards", "While hidden, nothing can be bolted. They are back on when the game starts.", { "Shown", "Hidden" }, [&] { Row r; if (r.Add("Shown", m.cards == 1)) m.ask.push_back("v 1"), m.cards = 1; if (r.Add("Hidden", m.cards == 0)) m.ask.push_back("v 0"), m.cards = 0; }); }; if (!all_ && grp == 0) cards_();
    for (int g = all_ ? 2 : grp; g >= (all_ ? 0 : grp); g--) { if (all_ && g == 0) cards_();
    for (int i = 0; i < (int)m.opts.size(); i++) { MenuOpt& o = m.opts[i]; if (o.grp != g || (all_ && o.host)) continue; ImGui::PushID(i); std::vector<std::string> w = o.pick; if (!o.odd.empty()) w.push_back("Now " + o.odd);
        OptLine(o.what.c_str(), o.help.c_str(), w, [&] { { Row r; for (int j = 0; j < (int)o.pick.size(); j++) if (r.Add(o.pick[j].c_str(), o.now == j) && o.now != j) { char b[24]; snprintf(b, sizeof b, "o %d %d", i, j); m.ask.push_back(b); o.now = j; o.odd.clear(); } if (!o.odd.empty()) { ImGui::SameLine(0, 8 * k); Told(("Now " + o.odd).c_str(), kMuted); } } }); ImGui::PopID(); } }
}
static void KeyPage(Menu& m) {
    const float k = S(); std::string group; ImDrawList* d = ImGui::GetWindowDrawList();
    for (int i = 0; i < (int)m.keys.size(); i++) { MenuKey& q = m.keys[i]; if (q.group != group) { group = q.group; ImGui::Dummy(ImVec2(1, 2 * k)); Sub(group.c_str()); } ImGui::PushID(i); const float x = ImGui::GetCursorPosX(); const ImVec2 p = ImGui::GetCursorScreenPos(); { Font f(fLabel, 15.5f); d->AddText(ImVec2(p.x, p.y + 5 * k), kInk, q.what.c_str()); }
        ImGui::SetCursorPosX(x + 395 * k); const bool on = m.capture == i; if (Button(on ? "Press a key" : q.chip.empty() ? "No key" : q.chip.c_str(), ImVec2(150 * k, 0), on)) m.capture = on ? -1 : i; char b[16];
        if (!q.usual) { ImGui::SameLine(0, 6 * k); if (Button("Reset", ImVec2(82 * k, 0), false)) { snprintf(b, sizeof b, "k %d", i); m.ask.push_back(b); m.capture = -1; } } if (!q.must && !q.chip.empty()) { ImGui::SameLine(0, 6 * k); if (Button("No key", ImVec2(88 * k, 0), false)) { snprintf(b, sizeof b, "n %d", i); m.ask.push_back(b); m.capture = -1; } }
        if (!q.clash.empty()) Told(q.clash.c_str(), RED_, 13.5f); ImGui::PopID(); }
    ImGui::Dummy(ImVec2(1, 4 * k)); Note("Click a key, then press the new one. Ctrl, Alt and Shift can go with it. Esc leaves it as it was. Red lines are clashes, also with the keys of your other mods."); { Row r; if (r.Add("All keys back to usual")) m.ask.push_back("r"), m.capture = -1; }
}
static void MenuPage(PanelView& v) {
    Menu& m = v.menu; const float k = S(); { Row r; static const char* const T[5] = { "Site guide", "Site", "Crew", "Options", "Keys" }; for (int j = 0; j < 5; j++) if (r.Add(T[j], m.tab == j, 128 * k)) m.tab = j, m.capture = -1; } ImGui::Dummy(ImVec2(1, 4 * k));
    if (m.tab == 0) GuidePage(v); else if (m.tab == 1) SitePage(m); else if (m.tab == 2) CrewPage(m); else if (m.tab == 3) OptionPage(m); else KeyPage(m);
}
// ---- light in the world: each box's sides that face you, faint, and its edges; what is behind the eye is cut off
void LightDraw(const MLImGui& g, const LightCam& c, const std::vector<LightBox>& plan, const std::vector<LightBox>& piece) {
    if (plan.empty() && piece.empty()) return; ImGui::SetAllocatorFunctions((ImGuiMemAllocFunc)g.alloc, (ImGuiMemFreeFunc)g.free, g.user); ImGui::SetCurrentContext((ImGuiContext*)g.context); const ImVec2 D = ImGui::GetIO().DisplaySize; ImDrawList* d = ImGui::GetBackgroundDrawList(); const double t = tan(c.fov * 0.5 * 3.14159265358979 / 180), NEAR_ = 0.15; const double* f = c.dir;
    double rx = -f[2], rz = f[0]; const double rl = sqrt(rx * rx + rz * rz); if (rl < 1e-6 || D.y < 1) return; rx /= rl; rz /= rl; const double u[3] = { -f[1] * rz, f[0] * rz - f[2] * rx, f[1] * rx }, F = D.y * 0.5 / t;
    struct P3 { double x, y, z; }; auto flat_ = [&](const P3& p) { return ImVec2((float)(D.x * 0.5 + p.x / p.z * F), (float)(D.y * 0.5 - p.y / p.z * F)); };
    static const int SIDE[6][4] = { { 0, 2, 6, 4 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 1, 3, 2 }, { 4, 5, 7, 6 } }, EDGE[12][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
    const ImDrawListFlags was = d->Flags; d->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    for (int set = 0; set < 2; set++) for (auto& b : set ? piece : plan) {
        P3 q[8]; int ahead = 0; for (int k = 0; k < 8; k++) { double r[3]; for (int a = 0; a < 3; a++) r[a] = b.at[a] - c.eye[a] + (k & 1 ? 1 : -1) * b.half[0] * b.axes[a] + (k & 2 ? 1 : -1) * b.half[1] * b.axes[3 + a] + (k & 4 ? 1 : -1) * b.half[2] * b.axes[6 + a];
            q[k] = { r[0] * rx + r[2] * rz, r[0] * u[0] + r[1] * u[1] + r[2] * u[2], r[0] * f[0] + r[1] * f[1] + r[2] * f[2] }; ahead += q[k].z > NEAR_; }
        if (!ahead) continue; const int R = b.rgba >> 24, G = b.rgba >> 16 & 255, B = b.rgba >> 8 & 255; const ImU32 fill = IM_COL32(R, G, B, set ? 62 : 22), line = IM_COL32(R, G, B, set ? 235 : 190); const float w = (set ? 2.4f : 1.6f) * std::max(1.f, D.y / 1080);
        for (int s = 0; s < 6; s++) {
            const int a = s / 2; double to = 0, mid[3]; for (int j = 0; j < 3; j++) mid[j] = b.at[j] + (s & 1 ? 1 : -1) * b.half[a] * b.axes[3 * a + j], to += (c.eye[j] - mid[j]) * (s & 1 ? 1 : -1) * b.axes[3 * a + j]; if (to <= 0) continue;
            ImVec2 o[8]; int n = 0; for (int j = 0; j < 4; j++) { const P3 &A = q[SIDE[s][j]], &Z = q[SIDE[s][(j + 1) & 3]]; const bool in = A.z > NEAR_, next = Z.z > NEAR_; if (in) o[n++] = flat_(A); if (in != next) { const double k = (NEAR_ - A.z) / (Z.z - A.z); o[n++] = flat_({ A.x + (Z.x - A.x) * k, A.y + (Z.y - A.y) * k, NEAR_ }); } }
            if (n > 2) d->AddConvexPolyFilled(o, n, fill);
        }
        for (auto& e : EDGE) { P3 A = q[e[0]], Z = q[e[1]]; if (A.z <= NEAR_ && Z.z <= NEAR_) continue; if (A.z <= NEAR_ || Z.z <= NEAR_) { P3& in = A.z <= NEAR_ ? A : Z; const P3& on = A.z <= NEAR_ ? Z : A; const double k = (NEAR_ - on.z) / (in.z - on.z); in = { on.x + (in.x - on.x) * k, on.y + (in.y - on.y) * k, NEAR_ }; } d->AddLine(flat_(A), flat_(Z), line, w); }
    }
    d->Flags = was;
}
void RopeDraw(const MLImGui& g, const LightCam& c, const std::vector<LightRope>& ropes) {
    if (ropes.empty()) return; ImGui::SetAllocatorFunctions((ImGuiMemAllocFunc)g.alloc, (ImGuiMemFreeFunc)g.free, g.user); ImGui::SetCurrentContext((ImGuiContext*)g.context); const ImVec2 D = ImGui::GetIO().DisplaySize; ImDrawList* d = ImGui::GetBackgroundDrawList(); const double t = tan(c.fov * 0.5 * 0.017453292519943295); const double* f = c.dir; const double NEAR_ = 0.1;
    double rx = -f[2], rz = f[0]; const double rl = sqrt(rx * rx + rz * rz); if (rl < 1e-6 || D.y < 1 || t <= 0) return; rx /= rl; rz /= rl; const double u[3] = { -f[1] * rz, f[0] * rz - f[2] * rx, f[1] * rx }, F = D.y * 0.5 / t;
    for (auto& r : ropes) {
        const double flat = hypot(r.b[0] - r.a[0], r.b[2] - r.a[2]), sag = 0.04 + sqrt(std::max(0.0, r.slack * std::max(1.0, flat) * 0.375)); double was[3] = { 0, 0, 0 }; bool had = false; const int N = 20;
        for (int k = 0; k <= N; k++) { const double s = k / (double)N; double p[3]; for (int j = 0; j < 3; j++) p[j] = r.a[j] + (r.b[j] - r.a[j]) * s - c.eye[j]; p[1] -= 4 * sag * s * (1 - s); double q[3] = { p[0] * rx + p[2] * rz, p[0] * u[0] + p[1] * u[1] + p[2] * u[2], p[0] * f[0] + p[1] * f[1] + p[2] * f[2] };
            if (had && (q[2] > NEAR_ || was[2] > NEAR_)) { double A[3], Z[3]; memcpy(A, was, sizeof A); memcpy(Z, q, sizeof Z); if (A[2] <= NEAR_ || Z[2] <= NEAR_) { double *in = A[2] <= NEAR_ ? A : Z, *on = A[2] <= NEAR_ ? Z : A; const double m = (NEAR_ - on[2]) / (in[2] - on[2]); for (int j = 0; j < 3; j++) in[j] = on[j] + (in[j] - on[j]) * m; }
                const ImVec2 a((float)(D.x * 0.5 + A[0] / A[2] * F), (float)(D.y * 0.5 - A[1] / A[2] * F)), b((float)(D.x * 0.5 + Z[0] / Z[2] * F), (float)(D.y * 0.5 - Z[1] / Z[2] * F)); const float w = (float)std::min(14.0, std::max(1.4, 0.022 * F / std::max(0.3, (A[2] + Z[2]) / 2))); d->AddLine(a, b, IM_COL32(40, 34, 22, 200), w + 1.6f); d->AddLine(a, b, IM_COL32(232, 196, 84, 255), w); }
            memcpy(was, q, sizeof was); had = true; }
    }
}
void PanelDraw(const MLImGui& g, PanelView& v) {
    Begin(g); const float k = S(); const ImVec2 disp = ImGui::GetIO().DisplaySize; X0 = 0;
    ImGui::SetNextWindowSize(ImVec2((v.kind == 'T' ? 860 : 590) * k, 0), ImGuiCond_Always); ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y * 0.5f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (ImGui::Begin("##stl_panel", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse)) {
        {   // it opens in the middle, and another page may be taller: then it moves up, so that its foot stays on the screen and off the game's toolbar
            const ImVec2 at = ImGui::GetWindowPos(), z = ImGui::GetWindowSize(); const float low = disp.y - 62 * k - z.y, top = 32 * k, y = std::max(std::min(at.y, low), std::min(top, at.y)); if (fabsf(y - at.y) > 0.5f) ImGui::SetWindowPos(ImVec2(at.x, y)); }
        Sheet(); if (Title(v.kind == 'M' ? "MESSAGE BOARD" : v.kind == 'D' ? "DISPATCH BOARD" : v.kind == 'S' ? "TRUCK SCALE" : v.kind == 'P' ? "LOCATION" : v.kind == 'L' ? v.payload.find('~') != std::string::npos ? "LARGE STACKER" : "LOADOUT" : v.kind == 'N' ? "SITE PLAN" : v.kind == 'T' ? "SITE MENU" : v.kind == 'H' ? "SHIFT BOARD" : "BEACON", "Close")) v.closed = true;
        if (v.kind == 'T') MenuPage(v);
        else if (v.kind == 'M') {
            std::vector<std::string> f = Fields(v.payload, 4); Lines(v, f, 1, 3, MSG_LONG); std::string& t = f[1 + std::min(2, std::max(0, v.line))];
            Sub("Numbers that keep themselves up to date"); { Row r; for (auto& l : LIVE) if (r.Add(l.what)) put(t, l.c, MSG_LONG), v.changed = true; }
            Sub("Ready to use"); { Row r; for (auto p : PRESET) { std::string n = p; n = shown(n.substr(0, n.find(SEP))); if (r.Add(n.c_str())) { const auto q = Fields(p, 3); for (int j = 0; j < 3; j++) f[1 + j] = q[j]; v.changed = true; } } }
            Sub("Light"); { Row r; if (r.Add("Steady", f[0] != "1")) f[0] = "0", v.changed = true; if (r.Add("Flashing", f[0] == "1")) f[0] = "1", v.changed = true; }
            if (v.changed) v.payload = Joined(f);
        } else if (v.kind == 'D') {
            std::vector<std::string> f = Fields(v.payload, 3); const int to = atoi(f[1].c_str()), way = atoi(f[0].c_str());
            Sub("Send the trucks to"); { Row r; if (r.Add("The emptiest tip", to == 0)) f[1] = "0", v.changed = true; for (auto& p : v.places) { ImGui::PushID(p.first); if (r.Add(p.second.c_str(), to == p.first)) f[1] = std::to_string(p.first), v.changed = true; ImGui::PopID(); } if (r.Add("Only my text", to == 1)) { f[1] = "1"; if (way == 0) f[0] = "3"; v.changed = true; } }
            Sub("Arrow"); { Row r; for (int j = to == 1 ? 1 : 0; j < 5; j++) if (r.Add(ARROWS[j], way == j)) f[0] = std::to_string(j), v.changed = true; }
            Sub(to == 1 ? "Your text" : "Your own name for it, or leave it empty"); v.line = 0; Lines(v, f, 2, 1, DSP_LONG); if (v.changed) v.payload = Joined(f);
        } else if (v.kind == 'S') {
            double t = atof(v.payload.c_str()); char b[48]; if (t > 0) snprintf(b, sizeof b, "%.0f t", t); else snprintf(b, sizeof b, "No target"); ImGui::Dummy(ImVec2(1, 4 * k)); { Font f(fBlack, 34); const float w = ImGui::CalcTextSize(b).x; ImGui::SetCursorPosX((ImGui::GetWindowWidth() - w) / 2); ImGui::TextUnformatted(b); }
            Sub("Load to give each truck"); { Row r; const float w = 82 * k; for (int d : { -10, -5, -1, 1, 5, 10 }) { char q[8]; snprintf(q, sizeof q, "%+d t", d); if (r.Add(q, false, w)) t = std::min(500.0, std::max(0.0, t + d)), v.changed = true; } }
            ImGui::Dummy(ImVec2(1, 2 * k)); { Row r; for (int d : { 20, 40, 60, 100, 150, 200, 250, 350 }) { char q[8]; snprintf(q, sizeof q, "%d t", d); if (r.Add(q, t == d, 82 * k)) t = d, v.changed = true; } } ImGui::Dummy(ImVec2(1, 2 * k)); { Row r; if (r.Add("No target", t <= 0)) t = 0, v.changed = true; }
            ImGui::Dummy(ImVec2(1, 4 * k)); Note("The loader signal beside the scale counts down to it and flashes green when the truck has it, red when it has more than a tenth too much."); if (v.changed) v.payload = std::to_string((int)t);
        } else if (v.kind == 'L') {
            double t = atof(v.payload.c_str()); char b[48]; const size_t sep_ = v.payload.find('~'); int mode = sep_ == std::string::npos ? 0 : atoi(v.payload.c_str() + sep_ + 1);
            if (mode) { Sub("What it does"); { Row r; static const char* const W[3] = { "Trucks, then heap", "Trucks only", "Heap only" }; for (int m = 1; m <= 3; m++) if (r.Add(W[m - 1], mode == m)) mode = m, v.changed = true; }
                Note(mode == 1 ? "It fills a truck that stops under its boom. When the truck pulls away it heaps on the ground again." : mode == 2 ? "It fills a truck that stops under its boom. When the truck pulls away it stops, and so do the belts that feed it." : "It takes no notice of trucks and heaps on the ground."); }
            if (t > 0) snprintf(b, sizeof b, "%.0f t", t); else snprintf(b, sizeof b, "To the rim"); ImGui::Dummy(ImVec2(1, 4 * k)); { Font f(fBlack, 34); const float w = ImGui::CalcTextSize(b).x; ImGui::SetCursorPosX((ImGui::GetWindowWidth() - w) / 2); ImGui::TextUnformatted(b); }
            Sub("Load to give each truck"); { Row r; for (int d : { -10, -5, -1, 1, 5, 10 }) { char q[8]; snprintf(q, sizeof q, "%+d t", d); if (r.Add(q, false, 82 * k)) t = std::min(400.0, std::max(0.0, t + d)), v.changed = true; } }
            ImGui::Dummy(ImVec2(1, 2 * k)); { Row r; for (int d : { 20, 40, 60, 100, 150, 200, 250, 350 }) { char q[8]; snprintf(q, sizeof q, "%d t", d); if (r.Add(q, t == d, 82 * k)) t = d, v.changed = true; } if (r.Add("To the rim", t <= 0)) t = 0, v.changed = true; }
            ImGui::Dummy(ImVec2(1, 4 * k)); Note(mode ? "It needs a gate cabinet for the material: its own, or an idle one of a bin within 90 m, which comes over by itself and goes back after." : "Stop under it and it fills by itself with what is in the bin, then shuts at this load. A bulk box holds 16 m3, about 27 t of gravel. The large bin holds 300 m3 and fills a 200 t truck in a quarter of a minute."); if (v.changed) v.payload = std::to_string((int)t) + (mode ? "~" + std::to_string(mode) : "");
        } else if (v.kind == 'N') { PlanPage(v);
        } else if (v.kind == 'H') {
            Note("The board counts loads and tonnes from truck scales and loadout bins, m3 on the conveyors, and what your site has earned."); ImGui::Dummy(ImVec2(1, 4 * k)); { Row r; if (r.Add("Start a new shift")) v.payload = "0", v.changed = true, v.closed = true; }
        } else if (v.kind == 'P') {
            std::vector<std::string> f = Fields(v.payload, 2); Sub("Name of this place"); v.line = 0; Lines(v, f, 1, 1, DSP_LONG);
            Sub("Ready to use"); { Row r; for (auto t : { "PARKING", "FUEL", "EAST PIT", "WEST PIT", "YARD", "CRUSHER", "BRIDGE", "GATE", "CONCRETE", "LUNCH" }) if (r.Add(t)) f[1] = t, v.changed = true; }
            Sub("Light"); { Row r; for (int j = 0; j < 6; j++) if (r.Add(j < 5 ? COLOURS[j] : "Off", atoi(f[0].c_str()) == j)) f[0] = std::to_string(j), v.changed = true; } if (v.changed) v.payload = Joined(f);
        } else {
            std::vector<std::string> f = Fields(v.payload, 2); Sub("Colour"); { Row r; for (int j = 0; j < 5; j++) if (r.Add(COLOURS[j], atoi(f[0].c_str()) == j)) f[0] = std::to_string(j), v.changed = true; }
            Sub("Flashes"); { Row r; for (int j = 0; j < 5; j++) if (r.Add(WHENS[j], atoi(f[1].c_str()) == j)) f[1] = std::to_string(j), v.changed = true; } ImGui::Dummy(ImVec2(1, 2 * k)); Note("It looks at machines and truck scales within 25 m."); if (v.changed) v.payload = Joined(f);
        }
        if (!v.live.empty()) { Rule(); Dim(v.live.c_str()); }
        ImGui::Dummy(ImVec2(1, 4 * k)); KeepOnScreen();
    }
    ImGui::End();
}
