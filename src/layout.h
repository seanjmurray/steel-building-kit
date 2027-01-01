// Layouts: what stands on a site, as a text file, and the other way round. For people who make maps, and to hand somebody a whole test site.
// One line for each piece: id, x, height, z, turned in degrees. "joint x height z" is a bolted pipe joint, "name = ..." what it is called, # a remark.
// "# part: NAME" begins a part that can be set up by itself; "# small part: NAME" one that also belongs to the small version. Older kits take both for remarks.
// They are read from mods\stl_layouts\*.txt and from steel_layout.txt in any mod's folder. Made by the host; free of charge; what stands already is left.
static std::set<std::string> padBrought;      // by name: what a staging pad ordered in this session
struct LayPiece { std::string id; double at[3]; float yaw; int part = -1; bool lie = false; double q[4] = { 0, 0, 0, 1 }; };      // lie: it is laid down with this turn (stage.h), not stood upright
struct LayPart { std::string name; bool small; int n; };
struct SiteLay { std::string name, from, map; std::vector<LayPart> parts; std::vector<LayPiece> p; std::vector<std::array<double, 3>> joints; int bad = 0; };
static SiteLay LayoutRead(const std::string& text, const std::string& usual) {
    SiteLay L; L.name = usual; size_t a = 0;
    while (a < text.size()) {
        size_t e = text.find('\n', a); if (e == std::string::npos) e = text.size(); std::string s = text.substr(a, e - a); a = e + 1; while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back(); size_t b = 0; while (b < s.size() && (unsigned char)s[b] <= ' ') b++; s = s.substr(b); if (!s.compare(0, 3, "\xEF\xBB\xBF")) s = s.substr(3); if (s.empty()) continue;
        if (s[0] == '#') { const bool sm = !s.compare(0, 14, "# small part: "); if ((sm || !s.compare(0, 8, "# part: ")) && L.parts.size() < 24) L.parts.push_back({ s.substr(sm ? 14 : 8, 40), sm, 0 }); continue; }
        if (!s.compare(0, 4, "name") && s.find('=') != std::string::npos) { std::string v = s.substr(s.find('=') + 1); while (!v.empty() && (v[0] == ' ' || v[0] == '"')) v.erase(0, 1); while (!v.empty() && (v.back() == ' ' || v.back() == '"')) v.pop_back(); if (!v.empty()) L.name = v.substr(0, 40); continue; }
        if (!s.compare(0, 3, "map") && s.find('=') != std::string::npos && s.find_first_not_of(" ", 3) == s.find('=')) { std::string v = s.substr(s.find('=') + 1); while (!v.empty() && v[0] == ' ') v.erase(0, 1); L.map = v.substr(0, 40); continue; }      // it belongs on this map only
        char id[64]; double x, y, z, w = 0; const int k = sscanf(s.c_str(), "%63s %lf %lf %lf %lf", id, &x, &y, &z, &w); bool ok = k >= 4 && std::isfinite(x + y + z + w) && fabs(x) < 1e4 && fabs(y) < 1e4 && fabs(z) < 1e4 && fabs(w) <= 720; for (const char* c = id; ok && *c; c++) ok = isalnum((unsigned char)*c) || *c == '_' || *c == '-';
        if (!ok || L.p.size() >= 2000 || L.joints.size() >= 2000) { L.bad++; continue; }
        if (!strcmp(id, "joint")) L.joints.push_back({ x, y, z }); else { L.p.push_back({ id, { x, y, z }, (float)(w * PI / 180), (int)L.parts.size() - 1 }); if (!L.parts.empty()) L.parts.back().n++; }
    }
    std::stable_sort(L.p.begin(), L.p.end(), [](const LayPiece& a, const LayPiece& b) { auto rank = [](const LayPiece& q) { return q.id == "stl_office" ? 0 : 1; }; return rank(a) < rank(b); }); return L;
}
static SiteLay LayoutPart(const SiteLay& A, int part) {        // one part of it; -1: the small version. The pipe joints are looked for by place, so all of them may stay
    SiteLay L; L.from = A.from; L.map = A.map; L.joints = A.joints; L.name = A.name + (part < 0 ? ", small version" : ": " + A.parts[part].name); for (auto& q : A.p) if (q.part < 0 || (part < 0 ? A.parts[q.part].small : q.part == part)) L.p.push_back(q); return L;
}
static std::string LayoutText(const char* name, int n) {       // what stands now: the lower first, so that everything finds what it stands on
    std::vector<int> v; for (int i = 0; i < n; i++) if (!all[i].moving && strncmp(all[i].id, "stl_demo", 8)) v.push_back(i); std::vector<bool> lone; std::stable_sort(v.begin(), v.end(), [](int a, int b) { return all[a].at[1] < all[b].at[1] - 0.05; });
    std::string o = std::string("# Steel Building Kit layout: piece, x, height, z, turned in degrees\nname = ") + name + "\n"; char b[200];
    for (int i : v) { snprintf(b, sizeof b, "%s %.3f %.3f %.3f %.2f\n", all[i].id, all[i].at[0], all[i].at[1], all[i].at[2], remainder(all[i].yaw, 2 * PI) * 180 / PI); o += b; }
    for (auto& j : jointPts) if (j.on) { snprintf(b, sizeof b, "joint %.3f %.3f %.3f\n", j.at[0], j.at[1], j.at[2]); o += b; } return o;
}
static std::vector<SiteLay> layouts_;
#ifndef STL_NO_FILES
static void LayoutsFind() {
    layouts_.clear(); for (auto& p : PacksNow()) { auto take = [&](const std::wstring& f, const std::string& usual) { const std::string t = fileText(f, 1 << 20); if (t.empty()) return; SiteLay L = LayoutRead(t, usual); L.from = p.name; if (!L.p.empty()) layouts_.push_back(L); };
        take(p.dir + L"\\steel_layout.txt", p.name); if (_stricmp(p.name.c_str(), "stl_layouts")) continue; WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((p.dir + L"\\*.txt").c_str(), &f); if (h == INVALID_HANDLE_VALUE) continue; do { const std::string n = plain_(f.cFileName); take(p.dir + L"\\" + f.cFileName, n.substr(0, n.size() - 4)); } while (layouts_.size() < 40 && FindNextFileW(h, &f)); FindClose(h); }
}
static std::string LayoutWrite(const std::string& name, const std::string& text) {      // "" when it could not
    wchar_t b[MAX_PATH]; const DWORD n = GetModuleFileNameW(NULL, b, MAX_PATH); if (!n || n >= MAX_PATH) return ""; std::wstring g = b; g = g.substr(0, g.find_last_of(L"\\/")) + L"\\mods\\stl_layouts"; CreateDirectoryW(g.c_str(), NULL);
    std::wstring w(name.begin(), name.end()); FILE* f = _wfopen((g + L"\\" + w + L".txt").c_str(), L"wb"); if (!f) return ""; const bool ok = fwrite(text.data(), 1, text.size(), f) == text.size(); fclose(f); return ok ? "mods\\stl_layouts\\" + name + ".txt" : "";
}
#else
static std::string written_; static void LayoutsFind() {} static std::string LayoutWrite(const std::string& name, const std::string& text) { written_ = text; return "mods\\stl_layouts\\" + name + ".txt"; }
#endif
// ---- setting one up: one piece ordered, set down, and on to the next while it settles; then once more over all of them
static struct Laying { bool on; SiteLay L; size_t k; int round, stage, tries, missed, came; DWORD at, began, seen; double off[3]; uintptr_t site; std::string why; double bank; bool paid; double due, spent; double pipes[3]; } lay_;      // paid: a site plan. Each piece that comes costs what it costs in the build menu; a layout is free
static void LayoutStart(const SiteLay& L, const double* here, uintptr_t site, DWORD now) {      // here: where its middle goes, on the ground; NULL: where it was made
    lay_ = Laying(); lay_.L = L; lay_.on = laying_ = true; lay_.round = 1; lay_.at = lay_.began = lay_.seen = now; lay_.site = site;
    if (here) { double lo = 1e9, m[2] = { 0, 0 }; for (auto& q : L.p) lo = std::min(lo, q.at[1]), m[0] += q.at[0] / L.p.size(), m[1] += q.at[2] / L.p.size(); lay_.off[0] = here[0] - m[0]; lay_.off[1] = here[1] - lo; lay_.off[2] = here[2] - m[1]; }
    ml->Log(MOD, "layout %s: %zu pieces, %zu pipe joints, moved by %.1f %.1f %.1f", L.name.c_str(), L.p.size(), L.joints.size(), lay_.off[0], lay_.off[1], lay_.off[2]);
}
// A layout that belongs on one map, such as Taco Valley. Only a script can ask how high the ground is, so the map's own board comes first and looks: does the ground fit at the places of the valley?
// Where it does not, the board takes itself away again and nothing else comes. What it found holds as long as this site is open
static int valley_; static uintptr_t valleyAt; static SiteLay valleyNext; static DWORD valleyAsked; static const char* const BOARD_ = "stl_demo_board";
static int Valley(uintptr_t site) { if (site != valleyAt) valleyAt = site, valley_ = 0, valleyNext = SiteLay(); return valley_; }      // 1: this is the map, -1: it is not, 0: not looked yet
static std::string LayoutGate(const SiteLay& L, const SiteLay& whole, uintptr_t site, DWORD now) {      // starts it, or says why not
    if (L.map.empty()) { LayoutStart(L, NULL, site, now); return ""; } const int v = Valley(site); if (v > 0) { LayoutStart(L, NULL, site, now); return ""; } if (v < 0) return L.name.substr(0, 40) + " can only be built on the map " + L.map + ". This is another map";
    SiteLay B; B.name = "Looking at the map"; B.from = L.from; for (auto& q : whole.p) if (q.id == BOARD_) { B.p.push_back(q); B.p[0].part = -1; break; } if (B.p.empty()) return L.name.substr(0, 40) + " has no map board";
    LayoutStart(B, NULL, site, now); valleyNext = L; valleyAsked = now ? now : 1; return "Is this the map " + L.map + "? Its board looks first";
}
static void LayoutStop(const char* t) { if (!lay_.on) return; valleyNext = SiteLay(); lay_.on = laying_ = false; ml->Log(MOD, "layout %s: %s. %d came, %d did not, %.0f s, paid $%.0f", lay_.L.name.c_str(), t, lay_.came, lay_.missed, (GetTickCount() - lay_.began) / 1000.0, lay_.spent); AcquireSRWLockExclusive(&placeLock); placeAsk = PlaceAsk(); placeOrder.state = 0; ReleaseSRWLockExclusive(&placeLock); }
static void LayoutTick(uintptr_t site, DWORD now) {      // every tick on the host, before PlaceTick
    if (!lay_.on) return; if (site != lay_.site) { LayoutStop("another site"); return; }
    if (!valleyNext.p.empty()) {      // the board is on its way or looking
        const int v = Valley(site); if (v > 0) { const SiteLay L = valleyNext; valleyNext = SiteLay(); LayoutStop("this is its map"); LayoutStart(L, NULL, site, now); return; }
        if (v < 0 || now - valleyAsked > 40000) { char b[120]; snprintf(b, sizeof b, v < 0 ? "Not built: %.40s belongs on the map %.40s" : "Not built: %.40s could not tell the map. Take its board away", valleyNext.name.c_str(), valleyNext.map.c_str()); ml->Toast(b); valleyNext = SiteLay(); LayoutStop("another map"); return; }
        if (lay_.k >= lay_.L.p.size()) return; }
    auto ask = [&](const LayPiece& q, const double* w) { AcquireSRWLockExclusive(&placeLock); placeAsk = PlaceAsk(); placeOrder.state = 0; placeAsk.id = q.id; memcpy(placeAsk.at, w, sizeof placeAsk.at); placeAsk.yaw = q.yaw; placeAsk.lie = q.lie; placeAsk.state = 1; placeAsk.asked = now; ReleaseSRWLockExclusive(&placeLock); };
    auto next = [&](bool ok) { if (!ok) { lay_.missed++; ml->Log(MOD, "layout: %s at %.1f %.1f did not come%s%s", lay_.L.p[lay_.k].id.c_str(), lay_.L.p[lay_.k].at[0], lay_.L.p[lay_.k].at[2], lay_.why.empty() ? "" : ": ", lay_.why.c_str()); } else lay_.why.clear(); if (double* b = Account(site)) { if (*b < lay_.bank) *b = lay_.bank; if (lay_.paid && ok && lay_.due > 0) *b -= lay_.due, lay_.spent += lay_.due; } lay_.due = 0; lay_.k++; lay_.stage = 0; lay_.tries = 0; lay_.at = now; };
    if (lay_.k >= lay_.L.p.size() && !lay_.L.p.empty() && lay_.L.p[0].lie) { char b[120]; snprintf(b, sizeof b, lay_.missed ? "The pad is laid out, but for %d parts: see modloader.log" : "%d parts lie on the staging pad", lay_.missed ? lay_.missed : lay_.came); ml->Toast(b); LayoutStop("laid out"); return; }
    if (lay_.k >= lay_.L.p.size()) {
        if (lay_.stage == 0) { lay_.stage = 9; lay_.at = now; AcquireSRWLockExclusive(&placeLock); placeAsk = PlaceAsk(); ReleaseSRWLockExclusive(&placeLock); return; }
        if (now - lay_.at < 5000) return; if (lay_.round == 1) { lay_.round = 2; lay_.k = 0; lay_.stage = 0; lay_.missed = 0; return; }
        int j = 0; quiet = true; for (auto& q : lay_.L.joints) { const double at[3] = { q[0] + lay_.off[0], q[1] + lay_.off[1], q[2] + lay_.off[2] }; const int k = nearJoint(at, 1.0, true); if (k >= 0) Toggle(k), j++; } if (lay_.pipes[2] > 0) { std::vector<std::array<double, 3>> open; for (auto& p : jointPts) if (!p.on && hypot(p.at[0] - lay_.pipes[0], p.at[2] - lay_.pipes[1]) < lay_.pipes[2]) open.push_back({ p.at[0], p.at[1], p.at[2] }); for (auto& p : open) { const int k = nearJoint(p.data(), 0.4, true); if (k >= 0) Toggle(k), j++; } ml->Log(MOD, "layout: %d of the plant's pipe joints bolted", j); }      // a plant's own pipes
        quiet = false; if (!lay_.L.joints.empty()) ml->Log(MOD, "layout: %d of %zu pipe joints bolted", j, lay_.L.joints.size());
        char b[160]; snprintf(b, sizeof b, lay_.missed ? "%.40s stands, but for %d pieces: see modloader.log" : "%.40s stands: %d pieces. Save your game", lay_.L.name.c_str(), lay_.missed ? lay_.missed : (int)lay_.L.p.size()); ml->Toast(b); LayoutStop("done"); return;
    }
    const LayPiece& q = lay_.L.p[lay_.k]; const double w[3] = { q.at[0] + lay_.off[0], q.at[1] + lay_.off[1], q.at[2] + lay_.off[2] };
    AcquireSRWLockShared(&placeLock); const int st = placeAsk.state, puts = placeAsk.puts, ord = placeOrder.state; const DWORD put = placeAsk.put; const std::string why = placeOrder.why; ReleaseSRWLockShared(&placeLock);
    AcquireSRWLockExclusive(&placeLock); placeAsk.asked = now; ReleaseSRWLockExclusive(&placeLock); if (now < lay_.at) return;
    if (lay_.stage == 0) { ask(q, w); lay_.stage = 1; lay_.at = now; if (double* b = Account(site)) lay_.bank = *b; return; }      // PlaceTick looks first which of them are there already
    if (st == 2) { next(true); return; }
    if (lay_.stage == 1) { if (st == 0) { AcquireSRWLockExclusive(&placeLock); placeOrder.id = q.id; placeOrder.why = ""; placeOrder.state = 1; placeOrder.at = now; ReleaseSRWLockExclusive(&placeLock); lay_.stage = 2; lay_.at = now; } else if (now - lay_.at > 9000) next(false); return; }
    if (lay_.stage == 2) {
        if (ord == 2) { if (const PlanPart* pp = planPart(q.id.c_str())) lay_.due = pp->usd; lay_.stage = 3; lay_.came++; lay_.at = now; return; } if (ord == 4) { ml->Toast("This game build cannot be asked for pieces"); LayoutStop("this game build cannot be asked"); return; }
        if (ord == 3 || now - lay_.at > 4000) { lay_.why = why; const bool seat = why.find("seat") != std::string::npos; if (!seat && ++lay_.tries >= 3) { next(false); return; } lay_.stage = 1; lay_.at = now + 1500; } return; }
    if (puts > 0 && now - put > 120 && q.lie) { static int (*lay)(const char*, const double*, const double*); if (!lay) lay = (int (*)(const char*, const double*, const double*))kit_("STL_LayV1"); AcquireSRWLockShared(&placeLock); const std::string who = placeAsk.name; ReleaseSRWLockShared(&placeLock); if (!lay || who.empty() || !lay(who.c_str(), q.at, q.q)) lay_.why = "the kit's code does not lay it down"; else padBrought.insert(who); next(lay_.why.empty()); return; }
    if (puts > 0 && now - put > 250 && lay_.round == 1) { next(true); return; }      // it is there: it may settle while the next one comes
    if (now - lay_.at > 9000) next(false);
}
static int LuaMap(void* L) { const int fits = (int)ml->luau->checknumber(L, 1), v = fits ? 1 : -1; const bool asked_ = !valleyNext.p.empty(); if (Valley(laySite_()) != v) ml->Log(MOD, "map board: this %s its map", fits ? "is" : "is not"); valley_ = v; ml->luau->pushnumber(L, asked_ && !fits ? 1 : 0); return 1; }      // from the map board. 1: it was only sent to look, and goes again
static std::string LayoutState() { if (!lay_.on) return ""; char b[200]; const size_t n = lay_.L.p.size(); if (lay_.why.find("seat") != std::string::npos) return "Get out of the machine, then it goes on"; snprintf(b, sizeof b, lay_.round == 1 ? "%.40s: %zu of %zu pieces" : "%.40s: looking it over, %zu of %zu", lay_.L.name.c_str(), std::min(n, lay_.k), n); return b; }
