// Tag lines: on foot under a hanging piece, a key ties a line to its nearest end and gives you the other. Walk and that end comes with you; hold still and
// the swing dies down. Two players, two lines. Whose game moves the piece also applies the pull; who holds what goes between players through the link
#include "body.h"
static std::unordered_map<std::string, int> inHoist;      // parts that hang together: hoist.h
struct TagLine { std::string piece; int eye; double hand[3], len; DWORD at; }; static std::map<int, TagLine> tagLines; static TagLine myTag; static bool tagHeld;
static const double TAG_REACH = 9, TAG_LONG = 18, TAG_SHORT = 2.0;
static void eyeAt(const SBPlaced& p, const TagDef* t, int e, double w[3]) { SB_World(p.at, p.yaw, t->eye[e], w); }
// what the lines on one piece do to it in one tick. Sideways only: the crane keeps the height
static void tagPull(const SBPlaced& p, const TagDef* t, const BodyRef& r, const std::vector<const TagLine*>& L, double dt, double v[3], double w[3]) {
    const double g = 9.81, most = std::min(14000.0, 0.09 * t->kg * g), it = perTwist(r); for (int k = 0; k < 3; k++) v[k] = r.m.v[k], w[k] = r.m.w[k];
    for (auto* l : L) {
        double e[3]; eyeAt(p, t, l->eye, e); const double dx = l->hand[0] - e[0], dz = l->hand[2] - e[2], d = hypot(dx, dz); if (d < 0.3 || d <= l->len) continue; const double nx = dx / d, nz = dz / d, over = d - l->len;
        const double rx = e[0] - r.pos[0], rz = e[2] - r.pos[2], arm = rz * nx - rx * nz, goes = (v[0] + w[1] * rz) * nx + (v[2] - w[1] * rx) * nz, per = r.m.perKg + arm * arm * it; if (per <= 0) continue;
        const double F = std::min(most, std::max(0.0, (std::min(1.4, 1.6 * over) - goes) / per / 0.35)); v[0] += F * r.m.perKg * nx * dt; v[2] += F * r.m.perKg * nz * dt; w[1] += arm * F * it * dt;
    }
    const double calm = exp(-0.9 * L.size() * dt), slow = exp(-0.25 * L.size() * dt); w[1] *= calm; v[0] *= slow; v[2] *= slow;
}
static void TagHold(uintptr_t site, int n) {                  // on every game, for the pieces it moves itself
    std::map<std::string, std::vector<const TagLine*>> by; for (auto& l : tagLines) by[l.second.piece].push_back(&l.second);
    for (auto& b : by) { int i = 0; while (i < n && b.first != all[i].name) i++; if (i >= n || all[i].moving || nails.count(all[i].name) || inHoist.count(all[i].name)) continue; const TagDef* t = tagOf(all[i].id); if (!t || t->kg < 250) continue;
        int me_ = 0; if (ml->version >= 5 && ml->Session && ml->Session(&me_) && ml->Simulator && ml->Simulator(site, all[i].machine) != me_) continue;
        BodyRef r; if (!bodyOf(all[i], &r) || r.m.active == 0xFFFFFFFFu) continue; double v[3], w[3]; tagPull(all[i], t, r, b.second, 1 / 60.0, v, w); bool fine = true; for (int k = 0; k < 3; k++) fine &= fabs(v[k]) < 20 && fabs(w[k]) < 10; if (!fine) continue;
        const float V[3] = { (float)v[0], (float)v[1], (float)v[2] }, W = (float)w[1]; wr(r.motion, V, 12); wr(r.motion + 20, &W, 4); }
}
static std::string tagText(const TagLine& l) { char b[200]; snprintf(b, sizeof b, "%s %d %.2f %.2f %.2f %.2f", l.piece.c_str(), l.eye, l.hand[0], l.hand[1], l.hand[2], l.len); return b; }
static bool tagRead(const char* s, TagLine* l) { char nm[96]; if (sscanf(s, "%95s %d %lf %lf %lf %lf", nm, &l->eye, l->hand, l->hand + 1, l->hand + 2, &l->len) != 6 || l->eye < 0 || l->eye > 1 || !(l->len > 0 && l->len < 40)) return false; for (double x : l->hand) if (!(fabs(x) < 1e5)) return false; l->piece = nm; l->at = GetTickCount(); return true; }
static bool TagAsk(const Peer& who, const std::string& s, bool may) {      // at the host's: a guest's line
    if (s.compare(0, 5, "#tag ")) return false; TagLine l; if (s == "#tag -" || !may) tagLines.erase(who.no); else if (tagRead(s.c_str() + 5, &l)) tagLines[who.no] = l; return true;
}
static void TagTable(Table& T) { for (auto& l : tagLines) T["#tag" + std::to_string(l.first)] = tagText(l.second); }
// for the picture: the lines there are, from eye to hand. The grid's code draws them
static double tagDraw[16][8]; static int tagDrawN; static DWORD tagDrawAt;
extern "C" __declspec(dllexport) int STL_LinesV1(double* out, int most) { AcquireSRWLockShared(&lookLock); const int n = GetTickCount() - tagDrawAt > 200 ? 0 : std::min(tagDrawN, most); memcpy(out, tagDraw, n * sizeof *tagDraw); ReleaseSRWLockShared(&lookLock); return n; }
static const char* titleOf_(const SBPlaced& p) { for (auto& q : TITLES) if (!strcmp(q.id, p.id)) return q.name; return shortName(p.name); }
static bool aloft(const SBPlaced& p, const TagDef* t, const double* me) {      // it hangs: its underside is over your feet, or it moves
    static std::unordered_map<std::string, std::pair<std::array<double, 3>, DWORD>> was; auto& w = was[p.name]; const DWORD now = GetTickCount(); if (!w.second || gap3(w.first.data(), p.at) > 0.04) { const bool first = !w.second; w.first = { p.at[0], p.at[1], p.at[2] }; w.second = first ? now - 5000 : now; }
    return p.at[1] + t->low > me[1] + 0.35 || now - w.second < 1500;
}
static void TagTick(uintptr_t site, int n, const double* me, bool here, DWORD now) {
    static uintptr_t lastSite_; if (site != lastSite_) { lastSite_ = site; tagLines.clear(); tagHeld = false; }
    int mine = 0; if (ml->version >= 5 && ml->Session) ml->Session(&mine);
    if (guest_) { tagLines.clear(); if (linked_) for (auto& e : link_.view) { int no; TagLine l; if (sscanf(e.first.c_str(), "#tag%d", &no) == 1 && no != mine && tagRead(e.second.c_str(), &l)) tagLines[no] = l; } }
    else for (auto it = tagLines.begin(); it != tagLines.end();) if (it->first != mine && now - it->second.at > 2000) it = tagLines.erase(it); else ++it;
    const bool press = Pressed_("tag") != 0, foot = here && onFoot(site) && !hidden; static DWORD sent; const bool may = !guest_ || (linked_ && link_.may);
    auto drop = [&](const char* why) { tagHeld = false; tagLines.erase(mine); if (guest_) link_.Ask("#tag -"); if (why) ml->Toast(why); };
    // the search for the bodies begins when there is something of ours on the site, a little each tick, and once more as fast when somebody ties a line
    if (!finder.found && !finder.given && n && now - siteAt > 4000) { std::vector<Aim_> ours; std::vector<std::pair<double, int>> near_; for (int i = 0; i < n; i++) if (!all[i].moving && tagOf(all[i].id)) near_.push_back({ hypot(all[i].at[0] - me[0], all[i].at[2] - me[2]), i }); std::sort(near_.begin(), near_.end()); for (size_t k = 0; k < near_.size() && k < 12; k++) ours.push_back(middleOf(all[near_[k].second], tagOf(all[near_[k].second].id))); FindBodies(site, ours, tagHeld ? 3000 : 900); }
    int at = -1, eye = 0; double best = TAG_REACH;
    if (tagHeld) { for (int i = 0; i < n; i++) if (myTag.piece == all[i].name) at = i; eye = myTag.eye;
        if (at < 0 || all[at].moving) { drop(NULL); at = -1; } else if (nails.count(all[at].name) && !inHoist.count(all[at].name)) { drop("Bolted: the tag line comes off"); at = -1; } else if (!foot) { drop("Tag line let go"); at = -1; } }
    else if (foot) for (int i = 0; i < n; i++) { if (all[i].moving || hypot(all[i].at[0] - me[0], all[i].at[2] - me[2]) > 25 || (nails.count(all[i].name) && !inHoist.count(all[i].name))) continue; const TagDef* t = tagOf(all[i].id); if (!t || t->kg < 250) continue;
        for (int e = 0; e < 2; e++) { double w[3]; eyeAt(all[i], t, e, w); const double d = hypot(w[0] - me[0], w[2] - me[2]); if (d < best && w[1] < me[1] + 25 && aloft(all[i], t, me)) best = d, at = i, eye = e; } }
    if (at >= 0) {
        const SBPlaced& P = all[at]; const TagDef* t = tagOf(P.id); double e[3]; eyeAt(P, t, eye, e); const double d = hypot(e[0] - me[0], e[2] - me[2]); static char key[24]; key[0] = 0; ml->KeyName(MOD, "tag", key, sizeof key); static char state[96]; MLCard c; memset(&c, 0, sizeof c); c.title = "Tag line"; c.state = state;
        if (press && !tagHeld) { if (!may) ml->Toast(!linked_ ? "No link to the host's game yet" : "The host has not given you a wrench yet"); else { tagHeld = true; myTag.piece = P.name; myTag.eye = eye; myTag.len = std::max(TAG_SHORT, d); sent = 0; Snd("hook", e, 1, 0); } }
        else if (press) drop("Tag line let go");
        if (tagHeld) {
            myTag.len = std::max(TAG_SHORT, std::min(myTag.len, d)); if (d - myTag.len > 4) myTag.len = d - 4;      // you take in what hangs loose; past 4 m of pull it slips through your hands
            const double fx = e[0] - me[0], fz = e[2] - me[2], f = std::max(0.1, hypot(fx, fz)); myTag.hand[0] = me[0] + fx / f * 0.35; myTag.hand[1] = me[1] + 1.05; myTag.hand[2] = me[2] + fz / f * 0.35; myTag.at = now;
            if (d > TAG_LONG + 4) drop("Too far: the tag line slips out of your hands");
            else { TagLine l = myTag; l.hand[0] = me[0], l.hand[2] = me[2]; if (!guest_) tagLines[mine] = l; else { tagLines[mine] = l; if (now - sent > 90) { sent = now; if (!link_.Ask("#tag " + tagText(l))) drop("The host's game does not answer"); } }
                snprintf(state, sizeof state, finder.given && !guest_ ? "The game's bodies were not found: it cannot pull" : !finder.found && !guest_ ? "Taking hold of it..." : d - myTag.len > 0.15 ? "Pulling" : "In your hands, slack"); c.hint = "Walk: this end comes with you. Stand still to calm the swing"; } }
        else { snprintf(state, sizeof state, "%.60s hangs, %.0f m to its end", titleOf_(P), d); c.hint = NULL; }
        if (tagHeld || d < 7) { c.keys = 1; c.key[0] = key; c.what[0] = tagHeld ? "Let go" : "Take the line at this end"; if (key[0]) ml->Card(&c); }
    } else if (press && foot) ml->Toast("Tag line: no piece hangs within 9 m of you");
    TagHold(site, n);
    for (auto& l : tagLines) { const int i = byName(n, l.second.piece); const TagDef* t = i < 0 ? 0 : tagOf(all[i].id); if (!t) continue; double e[3]; eyeAt(all[i], t, l.second.eye, e); const double over = hypot(l.second.hand[0] - e[0], l.second.hand[2] - e[2]) - l.second.len; if (over > 0.15) SndOn(l.second.piece.c_str(), "rope", e, std::min(1.0, 0.4 + 0.2 * over)); }      // a line under pull creaks
    AcquireSRWLockExclusive(&lookLock); tagDrawN = 0; for (auto& l : tagLines) for (int i = 0; i < n && tagDrawN < 16; i++) if (l.second.piece == all[i].name) { const TagDef* t = tagOf(all[i].id); if (!t) break; double* q = tagDraw[tagDrawN++]; eyeAt(all[i], t, l.second.eye, q); const double* h = l.first == mine ? myTag.hand : l.second.hand; q[3] = h[0]; q[4] = l.first == mine ? h[1] : h[1] + 1.05; q[5] = h[2]; q[6] = std::max(0.0, l.second.len + 0.0 - hypot(q[0] - h[0], q[2] - h[2])); q[7] = 0; break; }
    tagDrawAt = now; ReleaseSRWLockExclusive(&lookLock);
}
