// Where you look, and the light round what you look at
#include "shapes.h"
static auto shapes_x = growOf(SHAPES); static auto hugs_x = growOf(HUGS);      // and those of add-ons
#define SHAPES shapes_x
#define HUGS hugs_x.data()
#include "camera.h"
struct Look { double eye[3], dir[3]; bool ok; DWORD at; };
static Look look_; static SRWLOCK lookLock = SRWLOCK_INIT; static double camMe[3]; static bool camDraw; static uintptr_t camSite;
// ---- out of a machine on a bridge: the game sets you on the ground, which is under it. Then you are lifted onto the deck you were driving on
static const Shape* shapeOf(const char* id);
static double deckUnder(int n, double x, double z, double lo, double hi, double in) {      // the highest deck there whose top lies between lo and hi; in: so far from its edge at least. -1e9: none
    double best = -1e9; for (int i = 0; i < n; i++) {
        const char* d = all[i].id; if (all[i].moving || (strncmp(d, "stl_slab", 8) && (!frameTop(d) || frameSlab(d)) && strcmp(d, "stl_fb12") && strcmp(d, "stl_m_ramp"))) continue; const bool ramp = !strcmp(d, "stl_m_ramp");
        const double dx = x - all[i].at[0], dz = z - all[i].at[2]; if (dx * dx + dz * dz > 60) continue; const double c = cos(all[i].yaw), s = sin(all[i].yaw), lx = dx * c - dz * s, lz = dx * s + dz * c; const Shape* S = shapeOf(d); if (!S) continue;
        double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9, top = -1e9; for (int k = 0; k < S->n; k++) { const HugBox& b = HUGS[S->first + k]; x0 = std::min(x0, (double)b.lo[0]); x1 = std::max(x1, (double)b.hi[0]); z0 = std::min(z0, (double)b.lo[2]); z1 = std::max(z1, (double)b.hi[2]); if (lx >= b.lo[0] - 0.05 && lx <= b.hi[0] + 0.05 && lz >= b.lo[2] - 0.05 && lz <= b.hi[2] + 0.05) top = std::max(top, (double)b.hi[1]); }
        if (ramp) top = 0.253 + lz * 5.005 / 32;                  // smooth from end to end
        const double wide = ramp || !strncmp(d, "stl_slab", 8) ? 0 : in;      // slabs lie edge to edge along the bridge
        if (lx < x0 + in || lx > x1 - in || lz < z0 + wide - 0.05 || lz > z1 - wide + 0.05 || top < -1e8) continue; const double y = all[i].at[1] + top; if (y > lo && y < hi) best = std::max(best, y);
    } return best;
}
static void StepOut(uintptr_t site, int n, const double me[3], bool foot, bool host) {
    static double seat[3], deck; static DWORD left, sat; static int look; static double want; const DWORD now = GetTickCount();
    if (!foot) { memcpy(seat, me, sizeof seat); sat = now; left = 0; if (++look % 15 == 0) deck = deckUnder(n, me[0], me[2], me[1] - 5, me[1] + 1, 0); return; }
    if (!left) { left = now; want = 0; } if (!sat || left - sat > 1000 || now - left > 1500 || deck < -1e8 || !host || !ml->game_id || strcmp(ml->game_id, "8bc760ee0dcf")) return;
    if (want) { if (now - left > 1200) { ml->Log(MOD, "stepped out on a bridge: set on its deck at %.2f, now at %.2f", want, me[1]); sat = 0; } if (me[1] > want - 1.6) return; }
    if (me[1] > deck - 0.6 || hypot(me[0] - seat[0], me[2] - seat[2]) > 15) return;
    // where the game put you, or the nearest place toward the machine that has deck under it
    double to[3] = { me[0], 0, me[2] }, y = -1e9; for (int k = 0; k <= 40 && y < -1e8; k++) { const double t = k / 40.0; to[0] = me[0] + (seat[0] - me[0]) * t; to[2] = me[2] + (seat[2] - me[2]) * t; y = deckUnder(n, to[0], to[2], deck - 1, deck + 1, 0.4); }
    if (y < -1e8) return; to[1] = y + 1.05; const uintptr_t f = ml->Controlled(site); double was[3]; if (!f || !rd(f + 0x1140, was, sizeof was) || gap3(was, me) > 0.05) { static bool said; if (!said) { said = true; ml->Log(MOD, "stepped out on a bridge, but your place in the game was not found"); } return; }
    if (putHere(f + 0x1140, to, sizeof to)) want = to[1];
}
static CamFinder finder_("camera, tick"), frame_("camera, picture"); static double tickEye[3], tickDir[3]; static float tickFov = 55; static bool camOwn, camFoot;
// on foot what you control is your own figure; the name says so. In doubt: not on foot, and the camera is not questioned
static bool sits_;      // in a machine for certain: what you control has a name, and it is not that of a figure
static bool onFoot(uintptr_t site) {
    const uintptr_t m = ml->Controlled ? ml->Controlled(site) : 0; static uintptr_t was = 1; static bool is; if (m == was) return is; was = m; char b[64] = ""; if (m && ml->MachineName) ml->MachineName(m, b, sizeof b);
    std::string n = b; for (char& c : n) c = (char)tolower(c); is = !m; for (const char* w : { "walk", "figure", "player", "character", "human", "person", "worker", "operator" }) is |= n.find(w) != std::string::npos; sits_ = !is && b[0];
    static int said; if (said < 6) { said++; ml->Log(MOD, "you control %s: %s", m ? b : "nothing", is ? "on foot" : "a machine"); } return is;
}
static void LookNow(uintptr_t site, const double me[3], bool own) {          // each tick
    char set[16] = ""; ml->Setting(MOD, "aim", set, sizeof set); const bool foot = onFoot(site);
    Look got; got.at = GetTickCount(); got.ok = finder_.Tick(site, me, own, foot, got.eye, got.dir, got.at); const Look raw = got; const float fov = got.ok ? camFov(finder_.is) : 55;
    if (got.ok) {                                            // seen over your shoulder, the look begins at you, not at what is behind you
        const double t = (me[0] - got.eye[0]) * got.dir[0] + (me[1] + 0.7 - got.eye[1]) * got.dir[1] + (me[2] - got.eye[2]) * got.dir[2] - 0.4; if (t > 0) for (int i = 0; i < 3; i++) got.eye[i] += got.dir[i] * t; }
    if (!strcmp(set, "near")) got.ok = false;
    AcquireSRWLockExclusive(&lookLock); look_ = got; camSite = site; camOwn = own; camFoot = foot; memcpy(camMe, me, sizeof camMe); camDraw = raw.ok; if (raw.ok) memcpy(tickEye, raw.eye, sizeof tickEye), memcpy(tickDir, raw.dir, sizeof tickDir), tickFov = fov; ReleaseSRWLockExclusive(&lookLock);
}
// the camera for what is drawn over the picture, asked for while it is drawn. 1: given. Read then and there, once that place has proved itself at that
// moment too; until then, and whenever the two do not agree, the one the look goes by
extern "C" __declspec(dllexport) int STL_CameraV1(double eye[3], double dir[3], float* fov) {
    AcquireSRWLockExclusive(&lookLock); const DWORD now = GetTickCount(); if (!camSite || now - look_.at > 400) { ReleaseSRWLockExclusive(&lookLock); return 0; }
    double e[3], d[3]; bool ok = frame_.Tick(camSite, camMe, camOwn, camFoot, e, d, now); if (ok && camDraw && (gap3(e, tickEye) > 2.5 || dot3(d, tickDir) < 0.8)) ok = false;
    if (ok) memcpy(eye, e, sizeof e), memcpy(dir, d, sizeof d), *fov = camFov(frame_.is); else if (camDraw) memcpy(eye, tickEye, sizeof tickEye), memcpy(dir, tickDir, sizeof tickDir), *fov = tickFov;
    const int r = ok || camDraw; ReleaseSRWLockExclusive(&lookLock); return r;
}
// for the grid add-on, which picks its pipe joints the same way. 1: given
extern "C" __declspec(dllexport) int STL_LookV1(double eye[3], double dir[3]) {
    AcquireSRWLockShared(&lookLock); const Look l = look_; ReleaseSRWLockShared(&lookLock);
    if (!l.ok || GetTickCount() - l.at > 200) return 0; memcpy(eye, l.eye, sizeof l.eye); memcpy(dir, l.dir, sizeof l.dir); return 1;
}
static const Shape* shapeOf(const char* id) { static std::unordered_map<std::string, const Shape*> m; if (m.empty()) for (auto& s : SHAPES) m[s.id] = &s; auto it = m.find(id); return it == m.end() ? NULL : it->second; }
static bool liesHow(const SBPlaced& p, double o[3], double ax[9]);      // cut.h: how a loose piece lies
// how far along the look this piece is, m; -1: not in it. wide: as if it were this much bigger on all sides
static double seenAt(const Look& l, const SBPlaced& p, double wide) {
    const double c = cos(p.yaw), s = sin(p.yaw), r[3] = { l.eye[0] - p.at[0], l.eye[1] - p.at[1], l.eye[2] - p.at[2] };
    double o[3] = { r[0] * c - r[2] * s, r[1], r[0] * s + r[2] * c }, d[3] = { l.dir[0] * c - l.dir[2] * s, l.dir[1], l.dir[0] * s + l.dir[2] * c };
    { double z[3], ax[9]; if (fabs(r[0]) < 14 && fabs(r[2]) < 14 && fabs(r[1]) < 14 && liesHow(p, z, ax)) for (int k = 0; k < 3; k++) { o[k] = d[k] = 0; for (int j = 0; j < 3; j++) o[k] += ax[3 * k + j] * (l.eye[j] - z[j]), d[k] += ax[3 * k + j] * l.dir[j]; } }      // it lies on its side
    static const HugBox any = { { -.5f, 0, -.5f }, { .5f, 1, .5f } }; const Shape* S = shapeOf(p.id); const HugBox* b = S ? HUGS + S->first : &any; double best = -1;
    for (int k = S ? S->n : 1; k--; b++) {
        double in = 0, out = 40; for (int a = 0; a < 3 && in <= out; a++) {
            const double lo = b->lo[a] - wide - o[a], hi = b->hi[a] + wide - o[a]; if (fabs(d[a]) < 1e-9) { if (lo > 0 || hi < 0) in = 1e9; continue; }
            const double u = lo / d[a], v = hi / d[a]; in = std::max(in, std::min(u, v)); out = std::min(out, std::max(u, v)); }
        if (in <= out && (best < 0 || in < best)) best = in;
    }
    return best;
}
// how squarely you look at it: 0 on it, 1 a hand beside, 2 an arm beside; -1 not at all. t: how far off, m
static int seen_(const Look& l, const SBPlaced& p, double* t) {
    const Shape* S = shapeOf(p.id); (void)S; static const double WIDE[3] = { 0.03, 0.15, 0.4 };
    if (seenAt(l, p, WIDE[2]) < 0) return -1;
    for (int k = 0; k < 3; k++) { *t = seenAt(l, p, WIDE[k]); if (*t >= 0) return k; } return -1;
}
// light round a piece: the grid's code draws it over the picture. false: it does not, so the piece moves instead
struct GlowBox { double at[3], axes[9], half[3], rgba; }; static GlowBox glows[40]; static int glowN; static DWORD glowAt; static GlowBox marks_[12]; static int markN; static DWORD markAt;      // marks: lights that are there whatever you look at (lifteye.h)
extern "C" __declspec(dllexport) int STL_GlowV1(double* out, int most) {
    AcquireSRWLockShared(&lookLock); const int n = GetTickCount() - glowAt > 150 ? 0 : std::min(glowN, most); const int m = GetTickCount() - markAt > 400 ? 0 : std::min(markN, most - n); memcpy(out, glows, n * sizeof *glows); memcpy(out + n * (sizeof *glows / sizeof(double)), marks_, m * sizeof *marks_); ReleaseSRWLockShared(&lookLock); return n + m;
}
// how the game draws that piece: it may lie on a slope, and what CZ Site Build knows of it is its heading alone
static double drawAt[3], drawnPos[3], drawnAx[9]; static volatile DWORD drawnWhen, drawWant; static float drawYaw;
static void DrawnAs(const uint8_t* item) {                    // from draw_item, for every item: out again at once
    if (GetTickCount() - drawWant > 200) return; const double* p = (const double*)(item + 0x40); if (fabs(p[0] - drawAt[0]) > 0.15 || fabs(p[2] - drawAt[2]) > 0.15 || fabs(p[1] - drawAt[1]) > 0.35) return;      // its bolts are drawn from 0.44 m up: not those
   
    const float* A = (const float*)item; const double c = cos(drawYaw), s = sin(drawYaw), want[9] = { c, 0, -s, 0, 1, 0, s, 0, c }; double best = 2.9, ax[9];      // within some 15 degrees of upright
    for (int way = 0; way < 2; way++) {                        // the three axes stand in rows or in columns
        double m[9], fit = 0; bool ok = true; for (int i = 0; i < 3; i++) { double l = 0; for (int j = 0; j < 3; j++) { m[3 * i + j] = way ? A[4 * j + i] : A[4 * i + j]; l += m[3 * i + j] * m[3 * i + j]; fit += m[3 * i + j] * want[3 * i + j]; } ok &= l > 0.99 && l < 1.01; }
        if (ok && fit > best + 1e-6) best = fit, memcpy(ax, m, sizeof ax);
    }
    if (best <= 2.9) return; AcquireSRWLockExclusive(&lookLock); memcpy(drawnPos, p, sizeof drawnPos); memcpy(drawnAx, ax, sizeof ax); drawnWhen = GetTickCount(); ReleaseSRWLockExclusive(&lookLock);
}
#include "spots.h"
static auto spots_x = growOf(SPOTS);
#define SPOTS spots_x
// end: whose bolts the key works on, -1 none. A white light at each corner that has bolts of that end; joint: its middle, for a piece without spots
static bool Glow(const SBPlaced& p, unsigned rgba, const double* joint, int end = -1, int only = -1) {      // only: of the corners there, the one that is next: lit white, the others stay dim
    static int (*lit)(void) = NULL; static int tries = 0; if (!lit && tries < 400) { tries++; HMODULE m = GetModuleHandleW(L"stl_grid_code.dll"); if (!m) m = GetModuleHandleW(L"stl_grid_code.1.dll"); if (m) lit = (int (*)(void))(void*)GetProcAddress(m, "STLG_LitV1"); }
    if (!lit || !lit()) return false; const double c = cos(p.yaw), s = sin(p.yaw); double ax[9] = { c, 0, -s, 0, 1, 0, s, 0, c }, o[3] = { p.at[0], p.at[1], p.at[2] };
    static const HugBox any = { { -.5f, 0, -.5f }, { .5f, 1, .5f } }; const Shape* S = shapeOf(p.id); const HugBox* b = S ? HUGS + S->first : &any; const int n = std::min(23, S ? S->n : 1);
    AcquireSRWLockExclusive(&lookLock);
    if (gap3(drawAt, p.at) > 0.02 || drawYaw != p.yaw) { memcpy(drawAt, p.at, sizeof drawAt); drawYaw = p.yaw; drawnWhen = 0; } drawWant = GetTickCount();
    if (drawnWhen && GetTickCount() - drawnWhen < 300) { memcpy(ax, drawnAx, sizeof ax); static int said; if (said < 4 && gap3(drawnPos, p.at) > 0.05) { said++; ml->Log(MOD, "%s is drawn %.2f m above its place", p.name, drawnPos[1] - p.at[1]); } }      // its slope; its place is the one CZ Site Build gives
    else { double z[3], a[9]; if (liesHow(p, z, a)) memcpy(o, z, sizeof o), memcpy(ax, a, sizeof ax); }      // it toppled: the light lies down with it
    auto put = [&](const double* q, double* w) { for (int j = 0; j < 3; j++) w[j] = o[j] + q[0] * ax[j] + q[1] * ax[3 + j] + q[2] * ax[6 + j]; };
    for (int k = 0; k < n; k++, b++) {
        double mid[3]; GlowBox& g = glows[k]; for (int a = 0; a < 3; a++) mid[a] = (b->lo[a] + b->hi[a]) / 2, g.half[a] = (b->hi[a] - b->lo[a]) / 2 + 0.02;
        put(mid, g.at); memcpy(g.axes, ax, sizeof ax); g.rgba = rgba;
    }
    glowN = n; glowAt = GetTickCount();
    int lit_ = 0, nth = 0, spots_ = 0; if (only >= 0) for (auto& s : SPOTS) spots_ += s.end == end && !strcmp(s.id, p.id); if (joint && end >= 0) for (auto& s : SPOTS) if (s.end == end && glowN < 40 && !strcmp(s.id, p.id)) { GlowBox& g = glows[glowN++]; const double q[3] = { s.at[0], s.at[1], s.at[2] }; put(q, g.at); memcpy(g.axes, ax, sizeof ax); for (int j = 0; j < 3; j++) g.half[j] = s.half[j]; g.rgba = only < 0 || (spots_ > 4 ? nth * 4 / spots_ : nth) == only ? 0xFFFFFFFFu : 0xFFFFFF38u; nth++; lit_++; }
    if (joint && !lit_) { GlowBox& g = glows[glowN++]; const double q[3] = { joint[0], 0.15, joint[1] }; put(q, g.at); memcpy(g.axes, ax, sizeof ax); g.half[0] = g.half[1] = g.half[2] = 0.28; g.rgba = 0xFFFFFFFFu; }
    ReleaseSRWLockExclusive(&lookLock); return true;
}
