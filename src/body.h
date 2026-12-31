// The rigid body of a loose piece, found in the game's memory, to steer a hanging load by hand. The game's physics engine keeps one block per body:
// its middle (three doubles), its turn (a unit quaternion), its box, then pointers to its shape and to its motion: speed, spin, inertia, and one over its
// mass. We know what each piece weighs and where its middle is, so a block that has both right is that piece's. The list of all bodies is looked for
// from the site outward, a little each tick. Everything is read guarded; only speed and spin are ever written, after the block was checked again
#include "tags.h"
static auto tags_x = growOf(TAGS);
#define TAGS tags_x
struct Motion { float v[4], w[4], inv[4], frame[4], push[3], twist[3], perKg, damp, damp2, most, mostSpin, gravity; unsigned active, island; };      // 120 bytes; then, a byte each: how it is moved on, whether it may fall asleep, which ways it may go (all six: 63)
static_assert(sizeof(Motion) == 120, "the engine's layout");
struct BodyRef { uintptr_t at, motion; double pos[3]; float q[4]; Motion m; };
static struct Finder {
    uintptr_t list, site; int n, posBytes, motionAt; bool found, given; size_t next; unsigned reads; DWORD began, quickAt; int quick; std::string how;
    struct Block { uintptr_t at; short depth; int from, from2; }; std::vector<Block> todo; std::set<uintptr_t> known;
} finder;
static bool heap_(uintptr_t p) { return p > 0x100000 && p < 0x7FFFFFFF0000ull && !(p & 7); }
static bool unit_(const float* q) { const double s = (double)q[0] * q[0] + (double)q[1] * q[1] + (double)q[2] * q[2] + (double)q[3] * q[3]; return s > 0.999 && s < 1.001; }
static const TagDef* tagOf(const char* id) { static std::unordered_map<std::string, const TagDef*> m; if (m.empty()) for (auto& t : TAGS) m[t.id] = &t; auto i = m.find(id); return i == m.end() ? NULL : i->second; }
static std::unordered_map<std::string, double> heft_;      // a part on the hook weighs what hangs on it, as long as it hangs: how many times its own mass (hoist.h)
static double heftOf(const char* name) { if (heft_.empty()) return 1; auto h = heft_.find(name); return h == heft_.end() ? 1 : h->second; }
struct Aim_ { double at[3], perKg; };                         // where a piece's middle must be, and one over its mass
static Aim_ middleOf(const SBPlaced& p, const TagDef* t) { Aim_ a; SB_World(p.at, p.yaw, t->mid, a.at); a.perKg = 1 / (t->kg * heftOf(p.name)); return a; }
// one block: a body? posBytes 32: doubles, 16: floats
static bool readBody(uintptr_t at, int posBytes, int motionAt, BodyRef* r) {
    uint8_t b[176]; if ((at & 15) || !heap_(at) || !rd(at, b, sizeof b)) return false; memcpy(r->q, b + posBytes, 16); if (!unit_(r->q)) return false;
    if (posBytes == 32) memcpy(r->pos, b, 24); else for (int k = 0; k < 3; k++) r->pos[k] = ((float*)b)[k]; for (double x : r->pos) if (!(fabs(x) < 1e5)) return false;
    memcpy(&r->motion, b + motionAt, 8); r->at = at; return true;
}
static bool readMotion(BodyRef* r) { return !(r->motion & 15) && heap_(r->motion) && rd(r->motion, &r->m, sizeof r->m) && r->m.perKg >= 0 && r->m.perKg < 10 && fabs(r->m.gravity) < 100 && unit_(r->m.frame) && r->m.inv[0] >= 0 && r->m.inv[1] >= 0 && r->m.inv[2] >= 0; }
static bool itsOwn(const BodyRef& r, const Aim_& a, double within_) { return fabs(r.m.perKg / a.perKg - 1) < 1e-3 && hypot(hypot(r.pos[0] - a.at[0], r.pos[2] - a.at[2]), r.pos[1] - a.at[1]) < within_; }
// is this the list of bodies? the first few must look like bodies, and one of ours must be among them
static bool listHere(uintptr_t e, uint64_t n, const std::vector<Aim_>& ours) {
    if (!heap_(e) || n < 2 || n > 60000) return false; uintptr_t first[24]; const int k = (int)std::min<uint64_t>(24, n); finder.reads++; if (!rd(e, first, k * 8)) return false;
    static const int WAYS[2][2] = { { 32, 88 }, { 16, 72 } }; int way = -1, good_ = 0, bad_ = 0; BodyRef r;
    for (int i = 0; i < k; i++) { if (!first[i] || (first[i] & 1)) continue; bool ok = false; for (int w = 0; w < 2 && !ok; w++) if (way < 0 || way == w) { finder.reads++; if (readBody(first[i], WAYS[w][0], WAYS[w][1], &r)) way = w, ok = true; } if (ok) good_++; else if (++bad_ > 1) return false; }
    if (good_ < 1) return false; std::vector<uintptr_t> P(n); if (!rd(e, P.data(), n * 8)) return false;
    for (uintptr_t p : P) { if (!p || (p & 1)) continue; finder.reads++; if (!readBody(p, WAYS[way][0], WAYS[way][1], &r)) continue; bool close_ = false; for (auto& a : ours) close_ |= hypot(r.pos[0] - a.at[0], r.pos[2] - a.at[2]) < 1.5; if (!close_ || !readMotion(&r)) continue;
        for (auto& a : ours) if (itsOwn(r, a, 1.0)) { finder.list = e; finder.n = (int)n; finder.posBytes = WAYS[way][0]; finder.motionAt = WAYS[way][1]; return finder.found = true; } }
    return false;
}
static uintptr_t listFrom[2]; static int listKind;            // where the list's own start and count stand, once found: it may grow
static bool listNow() {                                        // the start and the count as they are now
    uintptr_t v[3]; if (!finder.found || !rd(listFrom[0], v, 24)) return false; if (listKind == 0) finder.n = (int)std::min<uint64_t>(60000, v[0]), finder.list = v[2]; else finder.list = v[0], finder.n = (int)std::min<uint64_t>(60000, (v[1] - v[0]) / 8); return heap_(finder.list) && finder.n > 0;
}
// a little of the search. true: found
static bool FindBodies(uintptr_t site, const std::vector<Aim_>& ours, unsigned most) {
    Finder& f = finder; if (f.site != site) { f = Finder(); f.site = site; f.began = GetTickCount(); f.todo.push_back({ site, 0, 0, 0 }); }
    if (f.found) return true; if (f.given || ours.empty()) return false;
    // where a player's game (8bc760ee0dcf) had the list: site+4A68, then +38, and the count, the room and the start at +10. Looked at first, now and then, before and during the search
    if (f.quick < 40 && GetTickCount() - f.quickAt > 250) { f.quick++; f.quickAt = GetTickCount(); uintptr_t a = 0, b_ = 0, v[3]; if (rd(site + 0x4A68, &a, 8) && heap_(a) && rd(a + 0x38, &b_, 8) && heap_(b_) && rd(b_ + 0x10, v, 24) && v[0] && v[0] <= v[1] && v[1] <= 1u << 20 && heap_(v[2]) && listHere(v[2], std::min<uint64_t>(v[0], 60000), ours)) { listFrom[0] = b_ + 0x10; listKind = 0; f.how = "the known place"; ml->Log(MOD, "tag lines: %d bodies found where this build keeps them", f.n); return true; } }
    static std::vector<uint8_t> b; const unsigned until = f.reads + most;
    while (f.reads < until) {
        if (f.next >= f.todo.size()) { f.given = true; ml->Log(MOD, "tag lines: the bodies were not found: %u reads, %u blocks", f.reads, (unsigned)f.todo.size()); return false; }
        const Finder::Block q = f.todo[f.next++]; size_t size = q.depth ? 0x1000 : 0x18000; b.resize(size); bool ok = false; for (; size >= 0x80 && !ok; ) { f.reads++; if (rd(q.at, b.data(), size)) ok = true; else size /= 2; } if (!ok) continue;
        const size_t m = size / 8; const uintptr_t* v = (const uintptr_t*)b.data();
        for (size_t i = 0; i + 2 < m; i++) {
            int kind = -1; uint64_t n = 0; uintptr_t e = 0;
            if (v[i] >= ours.size() && v[i] <= v[i + 1] && v[i + 1] <= 1u << 20 && heap_(v[i + 2])) kind = 0, n = v[i], e = v[i + 2];                    // count, room, start
            else if (heap_(v[i]) && v[i + 1] > v[i] && v[i + 2] >= v[i + 1] && v[i + 2] - v[i] < 8u << 20 && !((v[i + 1] - v[i]) & 7)) kind = 1, n = (v[i + 1] - v[i]) / 8, e = v[i];      // start, end, end of room
            if (kind < 0 || !listHere(e, std::min<uint64_t>(n, 60000), ours)) continue;
            listFrom[0] = q.at + 8 * i; listKind = kind; char t[160]; snprintf(t, sizeof t, "site%s+%X%s+%X, kind %d, %d", q.depth ? "" : "", q.depth ? q.from : (int)(8 * i), q.depth == 2 ? ">" : "", q.depth ? (int)(8 * i) : 0, kind, f.posBytes); f.how = t;
            ml->Log(MOD, "tag lines: %d bodies found, depth %d, %s, second step %X, after %u reads, %.1f s", f.n, q.depth, t, q.from2, f.reads, (GetTickCount() - f.began) / 1000.0); return true;
        }
        if (q.depth < 2 && f.todo.size() < 400000) for (size_t i = 0; i < m; i++) if (heap_(v[i]) && f.known.insert(v[i]).second) f.todo.push_back({ v[i], (short)(q.depth + 1), q.depth ? q.from : (int)(8 * i), q.depth ? (int)(8 * i) : 0 });
    }
    return false;
}
// the body of this piece: the nearest of its weight
static bool bodyOf(const SBPlaced& p, BodyRef* out) {
    const TagDef* t = tagOf(p.id); if (!t || !listNow()) return false; const Aim_ a = middleOf(p, t); static std::unordered_map<std::string, uintptr_t> last; BodyRef r;
    auto l = last.find(p.name); if (l != last.end() && readBody(l->second, finder.posBytes, finder.motionAt, &r) && readMotion(&r) && itsOwn(r, a, 1.5)) { *out = r; return true; }
    std::vector<uintptr_t> P(finder.n); if (!rd(finder.list, P.data(), P.size() * 8)) return false; double best = 1.5; bool ok = false;
    for (uintptr_t q : P) { if (!q || (q & 1) || !readBody(q, finder.posBytes, finder.motionAt, &r)) continue; const double d = hypot(hypot(r.pos[0] - a.at[0], r.pos[2] - a.at[2]), r.pos[1] - a.at[1]); if (d >= best || !readMotion(&r) || !itsOwn(r, a, best)) continue; best = d; *out = r; ok = true; }
    if (ok) last[p.name] = out->at; return ok;
}
// one over its inertia about the upright through its middle
static double perTwist(const BodyRef& r) {
    const float *a = r.q, *b = r.m.frame; const double x = (double)a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], y = (double)a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0], z = (double)a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], w = (double)a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    const double u[3] = { 2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x) }; return r.m.inv[0] * u[0] * u[0] + r.m.inv[1] * u[1] * u[1] + r.m.inv[2] * u[2] * u[2];      // the upright, as the inertia's own frame sees it
}
static bool wr(uintptr_t at, const void* v, size_t n) { return putHere(at, v, n); }
static bool rests(uintptr_t motion, bool may) { uint8_t b[3]; if (!rd(motion + sizeof(Motion), b, 3) || b[0] > 1 || b[1] > 1 || b[2] != 63) return false; const uint8_t v = may; return b[1] == v || wr(motion + sizeof(Motion) + 1, &v, 1); }      // may it fall asleep? A body that hangs or falls with others must not
