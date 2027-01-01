// The one menu: site guide, site, crew, options and keys. Its key opens it anywhere. The window (panel.cpp) draws it and leaves wishes in menu.ask
#pragma once
static const char* const KIT = "stl_steel_code";
struct KeyRow { const char *mod, *name, *group, *what, *def; };
static const KeyRow KEYROWS[] = {
    { MOD, "menu", "Menu", "Open or close this menu", "F6" }, { KIT, "nail", "Building", "Bolt or unbolt what you look at", "N" }, { KIT, "kind", "Building", "Choose which kind of piece the bolt key works on", "B" }, { KIT, "pin_key", "Building", "Pin or release a mat, ramp, crib or scaffold", "J" },
    { KIT, "pack_key", "Building", "Pack a loose part into the transport skid", "Y" }, { KIT, "unpack", "Building", "Take the last part out of the skid", "U" }, { KIT, "cards", "Building", "Hide or show the build cards", "none" }, { KIT, "tag", "Building", "Take or let go a tag line on a hanging piece", "H" },
    { MOD, "take", "Site", "Use, set or switch what you stand beside", "\\" }, { MOD, "next", "Site", "Power and income, then the next page", "]" }, { MOD, "back", "Site", "The page before", "[" } };
static const int NKEYS = sizeof KEYROWS / sizeof *KEYROWS;
struct OptRow { const char *mod, *name, *what, *help; bool host; const char* pick[10]; };      // value, words, value, words
static const OptRow OPTROWS[] = {
    { KIT, "aim", "The bolt key works on", "What you look at is best in crowded buildings.", false, { "look", "What I look at", "near", "The nearest piece" } },
    { KIT, "difficulty", "Bolting", "Hard: it must hang where it belongs, and each corner is bolted by itself.", true, { "easy", "Easy", "normal", "Normal", "hard", "Hard" } },
    { KIT, "placing", "Placing from the building view", "By crane, or a piece goes straight to its place and height.", true, { "crane", "By crane", "hang", "In place, you bolt it", "bolted", "In place, bolted" } },
    { KIT, "bolts", "How strong bolts are", "What they carry when a post is cut away under them.", true, { "weak", "Weak: it all comes down", "normal", "Normal", "strong", "Strong: they often hold" } },
    { KIT, "eyes", "Chain points (on trial)", "Only on loose parts: big sites run faster while you hold chains. Save first.", false, { "all", "On every part", "loose", "On loose parts" } },
    { KIT, "hoist", "Bolted parts move as one (on trial)", "By itself, for all of them. Without it, J at a section does it for that one.", true, { "no", "Off", "yes", "On" } },
    { MOD, "cables", "Cables between poles", "Power flows either way. Off can help a slow computer.", false, { "yes", "Drawn", "no", "Not drawn" } },
    { MOD, "lights", "Site lights", "The same switch as beside every light.", true, { "on", "On", "off", "Off" } },
    { MOD, "pay", "Income from the grid", "Contracts and orders always pay in full.", true, { "0", "None", "50", "Half", "100", "Normal", "200", "Double" } },
    { MOD, "ore_pay", "What sales silos pay", "In percent of the price at the station.", true, { "50", "50 %", "75", "75 %", "100", "100 %" } },
    { MOD, "contracts", "Contracts and supply orders", "Turn them off when you use another contract mod.", true, { "yes", "On", "no", "Off" } },
    { MOD, "prospecting", "Oil", "With the survey trailer, or known at every well pad.", true, { "yes", "Has to be found", "no", "Always known" } },
    { MOD, "water", "Hydro", "Real needs flowing water at the intake.", true, { "real", "Real water", "any", "Always runs" } },
    { MOD, "buy_coal", "Coal boxes", "Bought coal costs $1,000 a box when no press feeds the loader.", true, { "no", "Only your own coal", "yes", "Buy when empty" } },
    { MOD, "volume", "Sounds of the kit", "Machines, bolts and signals. Only for you, beside the game's own volume.", false, { "0", "Off", "25", "Low", "50", "Half", "75", "Normal", "100", "Full" } },
    { MOD, "ambience", "Birds and wind", "Quiet, and gone beside running machines.", false, { "on", "On", "off", "Off" } } };
// ---- names of keys as the Mod Loader reads them
struct KeyWord { int vk; const char* name; };
static const KeyWord KEYWORDS[] = { { 0x21, "PageUp" }, { 0x22, "PageDown" }, { 0x24, "Home" }, { 0x23, "End" }, { 0x2D, "Insert" }, { 0x2E, "Delete" }, { 0x26, "Up" }, { 0x28, "Down" }, { 0x25, "Left" }, { 0x27, "Right" }, { 0x20, "Space" }, { 0x09, "Tab" }, { 0x0D, "Enter" }, { 0x08, "Backspace" }, { 0x14, "CapsLock" }, { 0x13, "Pause" }, { 0x91, "ScrollLock" }, { 0x04, "Mouse3" }, { 0x05, "Mouse4" }, { 0x06, "Mouse5" }, { 0x6B, "NumpadPlus" }, { 0x6D, "NumpadMinus" }, { 0x6A, "NumpadStar" }, { 0x6F, "NumpadSlash" }, { 0x6E, "NumpadDot" }, { 0xBA, ";" }, { 0xBF, "/" }, { 0xC0, "`" }, { 0xDB, "[" }, { 0xDC, "\\" }, { 0xDD, "]" }, { 0xDE, "'" }, { 0xBC, "," }, { 0xBE, "." }, { 0xBD, "-" }, { 0xBB, "=" } };
static std::string wordOf(int vk) { char b[12]; if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, (char)vk); if (vk >= 0x70 && vk <= 0x87) { snprintf(b, sizeof b, "F%d", vk - 0x6F); return b; } if (vk >= 0x60 && vk <= 0x69) { snprintf(b, sizeof b, "Num%d", vk - 0x60); return b; } for (auto& k : KEYWORDS) if (k.vk == vk) return k.name; return ""; }
static std::string lowKey(const std::string& s) { std::string o; for (char c : s) if (c != ' ' && c != '\t') o += (char)tolower((unsigned char)c); return o; }
struct KeyChord { int mods; std::string key; };                  // 1 ctrl, 2 alt, 4 shift
static bool chordOf(std::string t, KeyChord* c) {
    t = lowKey(t); c->mods = 0; for (size_t p; (p = t.find('+')) != std::string::npos && p + 1 < t.size();) { const std::string m = t.substr(0, p); if (m == "ctrl" || m == "control") c->mods |= 1; else if (m == "alt") c->mods |= 2; else if (m == "shift") c->mods |= 4; else return false; t = t.substr(p + 1); }
    static const char* const SAME[][2] = { { "pgup", "pageup" }, { "pgdn", "pagedown" }, { "pgdown", "pagedown" }, { "ins", "insert" }, { "del", "delete" }, { "return", "enter" }, { "spacebar", "space" }, { "middlemouse", "mouse3" } }; for (auto& s : SAME) if (t == s[0]) t = s[1]; if (!t.compare(0, 6, "numpad") && t.size() == 7 && isdigit((unsigned char)t[6])) t = "num" + t.substr(6);
    c->key = t; if (t.size() == 1 && isalnum((unsigned char)t[0])) return true; for (int vk = 1; vk < 256; vk++) if (lowKey(wordOf(vk)) == t) return true; return false;
}
static bool sameKey(const std::string& a, const std::string& b) {      // either may hold several, "Up or O". The loader lets Shift pass when a key does not ask for it
    auto parts = [](const std::string& t) { std::vector<std::string> o; std::string s = t; for (size_t p; (p = s.find(" or ")) != std::string::npos;) o.push_back(s.substr(0, p)), s = s.substr(p + 4); o.push_back(s); return o; };
    for (auto& x : parts(a)) for (auto& y : parts(b)) { KeyChord p, q; if (chordOf(x, &p) && chordOf(y, &q) && p.key == q.key && (p.mods & 3) == (q.mods & 3)) return true; } return false;
}
// ---- keys of other mods: read from their settings files, once each time the menu opens
struct Taken_ { std::string who, name, key; }; static std::vector<Taken_> othersKeys;
static void AddKeysOf(const std::string& who, const std::string& text) {
    size_t a = 0; while (a < text.size()) { size_t e = text.find('\n', a); if (e == std::string::npos) e = text.size(); std::string l = text.substr(a, e - a); a = e + 1; const size_t b = l.find_first_not_of(" \t\r"); if (b == std::string::npos || l[b] == '#' || l[b] == ';' || l[b] == '[') continue; const size_t q = l.find('=', b); if (q == std::string::npos || q == b) continue;
        auto trim = [](std::string s) { while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back(); size_t i = 0; while (i < s.size() && isspace((unsigned char)s[i])) i++; return s.substr(i); }; std::string v = l.substr(q + 1); const size_t h = v.find('#'); if (h != std::string::npos) v = v.substr(0, h); v = trim(v); KeyChord c; if (v.empty() || v.find_first_not_of("0123456789") == std::string::npos || !chordOf(v.substr(0, v.find(" or ")), &c)) continue; othersKeys.push_back({ who, trim(l.substr(b, q - b)), v }); }
}
static void OthersKeys() {
    othersKeys.clear(); othersKeys.push_back({ "Mod Loader", "its own menu", "F10" }); static const char* const GAME[] = { "W", "A", "S", "D", "P", "Space" }; for (auto g : GAME) othersKeys.push_back({ "Dirt Town", "the game itself", g });
#ifndef STL_NO_FILES
    wchar_t dir[MAX_PATH]; const DWORD n = GetModuleFileNameW(NULL, dir, MAX_PATH); if (!n || n >= MAX_PATH - 24) return; wchar_t* cut = wcsrchr(dir, L'\\'); if (!cut) return; wcscpy(cut + 1, L"mod_configs\\"); const std::wstring root = dir; WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((root + L"*.ini").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return;
    int files = 0; do { std::string who; for (const wchar_t* p = f.cFileName; *p; p++) who += *p < 128 ? (char)*p : '?'; if (who.size() > 4) who.resize(who.size() - 4); if (who == MOD || who == KIT || who == "mod_loader") continue; if (f.nFileSizeHigh || f.nFileSizeLow > 262144) continue; FILE* t = _wfopen((root + f.cFileName).c_str(), L"rb"); if (!t) continue; std::string s(f.nFileSizeLow, 0); s.resize(fread(&s[0], 1, s.size(), t)); fclose(t); AddKeysOf(who, s); } while (++files < 300 && FindNextFileW(h, &f)); FindClose(h);
#endif
}
static bool RawDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
static bool (*keyDown)(int) = &RawDown;
static std::string get_(const char* mod, const char* name) { char v[96] = ""; ml->Setting(mod, name, v, sizeof v); return v; }
static DWORD keysQuiet;                                        // until then no key of ours does anything: the one just chosen is still down
static bool KeysQuiet(DWORD now) { return keysQuiet && (int)(keysQuiet - now) > 0; }
static void QuietKit(int ms) { static void (*f)(int); if (!f) f = (void (*)(int))kit_("STL_QuietV1"); if (f) f(ms); }
static int KitCards(int set) { static int (*f)(int); if (!f) f = (int (*)(int))kit_("STL_CardsV1"); return f ? f(set) : -1; }
static bool readyToPress; static int menuTab; static DWORD menuFilled;
// one look at the keyboard while a key is being chosen: the chord that went down, "" while there is none yet, "esc" to leave it
static std::string Caught() {
    int down = 0; for (int vk = 1; vk < 0xDF && !down; vk++) if (vk == 0x1B || !wordOf(vk).empty()) if (keyDown(vk)) down = vk;
    if (!readyToPress) { if (!down) readyToPress = true; return ""; } if (!down) return ""; if (down == 0x1B) return "esc"; std::string s = (keyDown(0x11) ? "Ctrl+" : ""); if (keyDown(0x12)) s += "Alt+"; if (keyDown(0x10)) s += "Shift+"; return s + wordOf(down);
}
static void SetKey(int k, const std::string& chord) { const KeyRow& r = KEYROWS[k]; ml->SetSetting(r.mod, r.name, chord.c_str()); if (r.mod == KIT && !strcmp(r.name, "nail")) ml->SetSetting(MOD, "bolt", chord.c_str()); ml->Log(MOD, "key %s of %s is now %s", r.name, r.mod, chord.c_str()); }
// ---- a big site without CZ Opti: the game looks through every piece on every frame, and CZ Opti (in the CZ Enhanced Pack) is what cuts that short. Every computer needs its own
static bool OptiFound() { return GetModuleHandleW(L"cz_opti.dll") || GetModuleHandleW(L"cz_opti.1.dll"); }
static bool (*optiHere)() = &OptiFound; static const int BIGSITE = 300; static bool optiTold;
static void OptiTell(int n, const char* what) {               // once in each game
    if (optiTold || n < BIGSITE || optiHere()) return; optiTold = true; ml->Toast("CZ Opti is not running on this computer. Expect a low frame rate on a site this big");
    ml->Log(MOD, "%s: %d pieces, and CZ Opti is not running on this computer. It comes with the CZ Enhanced Pack (folder cz_opti, it needs the file cz_opti.dll). Without it the frame rate falls the more pieces stand", what, n);
}
static void MenuFill(Menu& m) {                                // under panelLock
    m.host = isHost; m.keys.clear(); m.opts.clear(); m.crew.clear(); m.site.clear(); m.plans.clear(); m.cards = KitCards(-1); m.may = mine(); m.know = isHost || shared;
    std::string now_k[NKEYS]; for (int k = 0; k < NKEYS; k++) { now_k[k] = get_(KEYROWS[k].mod, KEYROWS[k].name); if (now_k[k].empty()) now_k[k] = KEYROWS[k].def; }
    for (int k = 0; k < NKEYS; k++) { MenuKey q; q.group = KEYROWS[k].group; q.what = KEYROWS[k].what; char chip[40] = ""; ml->KeyName(KEYROWS[k].mod, KEYROWS[k].name, chip, sizeof chip); q.chip = chip; q.usual = lowKey(now_k[k]) == lowKey(KEYROWS[k].def); q.must = !k || (KEYROWS[k].mod == KIT && !strcmp(KEYROWS[k].name, "nail"));
        for (int j = 0; j < NKEYS && q.clash.empty(); j++) if (j != k && sameKey(now_k[k], now_k[j])) q.clash = std::string("Same key as: ") + KEYROWS[j].what; for (auto& o : othersKeys) if (q.clash.empty() && sameKey(now_k[k], o.key)) q.clash = "Also used by " + o.who + (o.who == "Dirt Town" ? std::string() : ": " + o.name); m.keys.push_back(q); }
    for (auto& o : OPTROWS) { MenuOpt q; q.grp = o.mod == KIT ? 0 : !strcmp(o.name, "volume") || !strcmp(o.name, "ambience") ? 2 : 1; q.what = o.what; q.help = o.help; q.host = o.host; q.now = -1; const std::string v = get_(o.mod, o.name); for (int j = 0; j < 10 && o.pick[j]; j += 2) { if (v == o.pick[j]) q.now = j / 2; q.pick.push_back(o.pick[j + 1]); } if (q.now < 0 && !v.empty()) q.odd = v; m.opts.push_back(q); }
    static int (*crew_)(char*, int); if (!crew_) crew_ = (int (*)(char*, int))kit_("STL_CrewV1"); static char b[4096]; b[0] = 0; if (isHost && crew_ && crew_(b, sizeof b) > 0) { std::string s = b; size_t a = 0; while (a < s.size()) { size_t e = s.find('\n', a); if (e == std::string::npos) e = s.size(); const auto f = Fields(s.substr(a, e - a), 4); a = e + 1; if (f[3].empty()) continue; m.crew.push_back({ strtoull(f[0].c_str(), 0, 10), f[3], atoi(f[1].c_str()), atoi(f[2].c_str()) }); } }
    const Totals& t = now_; char q[96]; auto line = [&](const char* a, const char* c) { m.site.push_back({ a, c }); };
    if (!t.offices) line("Income", "Set down a grid office to get paid"); else { snprintf(q, sizeof q, "%s$%.0f a minute", t.perMin < -0.5 ? "-" : "", fabs(t.perMin)); line("Income", q); }
    snprintf(q, sizeof q, "Making %.1f MW, using %.1f", t.wind + t.solar + t.hydro + t.steam + t.genset + t.other, t.used); line("Power", q); snprintf(q, sizeof q, "Sold %.1f MW, bought %.1f. The line sells up to %.0f", t.sold, t.bought, lineSells); if (t.offices) line("Grid", q);
    snprintf(q, sizeof q, "Wind %.1f, sun %.1f, water %.1f, steam %.1f, generators %.1f MW", t.wind, t.solar, t.hydro, t.steam, t.genset); if (t.other > 0) snprintf(q + strlen(q), sizeof q - strlen(q), ", more %.1f", t.other); line("Made by", q);
    m.opti = optiHere(); m.wrong.clear(); if (!m.opti && meterPieces >= BIGSITE) m.wrong.push_back("CZ Opti is not running on this computer. A site this big needs it: it comes with the CZ Enhanced Pack"); for (size_t k = 0; k < problems.size() && k < 6; k++) m.wrong.push_back(problems[k]);
    std::vector<std::string> P; for (auto& d : devKind) if (d.second == 'N') P.push_back(d.first); for (auto& n : P) { auto d = dev.find(n); char ti[64] = "", st[112] = "", hi[96] = ""; PlanCard(n, d == dev.end() ? usualOf('N') : d->second, ti, sizeof ti, st, sizeof st, hi, sizeof hi); m.plans.push_back({ n, ti, st }); }
    m.lays.clear(); m.laying = LayoutState(); if (isHost) for (auto& l : layouts_) { snprintf(q, sizeof q, "%zu pieces, from %.40s", l.p.size(), l.from.c_str()); MenuLay y; y.name = l.name; y.what = q; y.shut = false; if (!l.map.empty()) { const int v = Valley(laySite_()); y.shut = v < 0; snprintf(q, sizeof q, v > 0 ? "%zu pieces. This is its map, %.40s" : "%zu pieces. Only on the map %.40s: its board looks first", l.p.size(), l.map.c_str()); if (v < 0) snprintf(q, sizeof q, "Only on the map %.40s. This is another map", l.map.c_str()); y.what = q; } y.big = l.p.size() >= (size_t)BIGSITE; y.small = 0; if (l.parts.size() > 1) for (auto& a : l.parts) y.parts.push_back({ a.name, a.n }), y.small += a.small ? a.n : 0; m.lays.push_back(y); }
}
static uintptr_t laySite;                                      // the site of this tick
static void LayoutDo(const std::string& ask, const double* me, DWORD now) {
    int i = -1; if (ask == "l x") { LayoutStop("stopped"); ml->Toast("Stopped. What came stays"); return; }
    if (ask == "l s") { int n = SB_AllPlaced(laySite, all, 2048); n = std::min(2048, std::max(0, n)); placedN = n; int c = 0; for (int k = 0; k < n; k++) c += !all[k].moving; if (!c) { ml->Toast("Nothing stands here yet"); return; } SYSTEMTIME t; GetLocalTime(&t); char b[64]; snprintf(b, sizeof b, "site_%02d%02d_%02d%02d", t.wMonth, t.wDay, t.wHour, t.wMinute); const std::string f = LayoutWrite(b, LayoutText(b, n)); ml->Toast(f.empty() ? "It could not be written: is the game's folder write protected?" : ("Saved: " + f).c_str()); ml->Log(MOD, "layout saved: %d pieces, %s", c, f.c_str()); LayoutsFind(); return; }
    if (ask.size() > 4 && ask[2] == 'b') {                      // a site plan, built for you: what still lacks, step by step, at its price
        if (lay_.on) return; AcquireSRWLockShared(&planLock); auto o = sitePlans.find(ask.substr(4)); const bool there = o != sitePlans.end(); SitePlan q; if (there) q = o->second; ReleaseSRWLockShared(&planLock);
        if (!there || q.plan.pieces.empty() || q.done.size() != q.plan.pieces.size()) { ml->Toast("The plan is still being drawn up: once more in a moment"); return; } if (!q.left) { ml->Toast("All of it stands already"); return; }
        const PlanSet s = PlanOf(Fields(q.set, 10)); if (s.type != 2 && !s.base && !q.anchored) { ml->Toast("Choose ready-made bays in the plan: anchor plates need your own concrete first"); return; }
        double rise = 0; for (double h : q.h) rise = std::max(rise, fabs(h - q.at[1] + (s.type == 3 ? 0 : s.type == 0 && s.base ? 0.55 : 0))); static std::string sure; static DWORD sureAt; char g[120];
        if (s.type != 2 && rise > 0.8 && !(sure == ask && now - sureAt < 20000)) { sure = ask; sureAt = now; snprintf(g, sizeof g, "The ground there is up to %.1f m higher or lower. Level it, or press again to build anyway", rise); ml->Toast(g); return; } sure.clear();
        SiteLay L; L.name = q.plan.title; double usd = 0; for (size_t k = 0; k < q.plan.pieces.size(); k++) { if (q.done[k]) continue; const PlanPiece& p = q.plan.pieces[k]; LayPiece y; y.id = p.part->id; planWorld(q, p.p, y.at); y.yaw = q.yaw + p.yaw; L.p.push_back(y); usd += p.part->usd; }
        char b[120]; double* bank_ = Account(laySite); if (bank_ && *bank_ < usd) { snprintf(b, sizeof b, "It costs $%.0f and you have $%.0f", usd, std::max(0.0, *bank_)); ml->Toast(b); return; }
        LayoutStart(L, NULL, laySite, now); lay_.paid = true; if (s.type == 3) { const double m[3] = { (q.plan.x0 + q.plan.x1) / 2, 0, (q.plan.z0 + q.plan.z1) / 2 }; double w[3]; planWorld(q, m, w); lay_.pipes[0] = w[0]; lay_.pipes[1] = w[2]; lay_.pipes[2] = hypot(q.plan.x1 - q.plan.x0, q.plan.z1 - q.plan.z0) / 2; } snprintf(b, sizeof b, "%zu pieces for $%.0f. Stay on foot and stand clear", L.p.size(), usd); ml->Toast(b); return; }
    int part = 0; const int got = sscanf(ask.c_str() + 2, "%*c %d %d", &i, &part); if (got < 1 || i < 0 || i >= (int)layouts_.size() || lay_.on) return;
    if (ask[2] == 'q') { if (got < 2 || part < -1 || part >= (int)layouts_[i].parts.size()) return; const SiteLay L = LayoutPart(layouts_[i], part); if (L.p.empty()) return; OptiTell(meterPieces + (int)L.p.size(), "layout"); const std::string say = LayoutGate(L, layouts_[i], laySite, now); if (!say.empty()) ml->Toast(say.c_str()); return; }      // a part of it, or the small version
    OptiTell(meterPieces + (int)layouts_[i].p.size(), "layout");
    if (ask[2] == 'h' && !layouts_[i].map.empty()) { ml->Toast("It stands at its own places on its own map, nowhere else"); return; }
    if (ask[2] == 'h') { static int (*look)(double*, double*); if (!look) look = (int (*)(double*, double*))kit_("STL_LookV1"); double e[3], d[3] = { 0, 0, 1 }; if (!look || !look(e, d) || hypot(d[0], d[2]) < 0.1) d[0] = 0, d[2] = 1; const double h = hypot(d[0], d[2]); double r = 0, m[2] = { 0, 0 }; const SiteLay& L = layouts_[i]; for (auto& q : L.p) m[0] += q.at[0] / L.p.size(), m[1] += q.at[2] / L.p.size(); for (auto& q : L.p) r = std::max(r, hypot(q.at[0] - m[0], q.at[2] - m[1])); r = std::min(r, 90.0) + 8; const double to[3] = { me[0] + d[0] / h * r, me[1] - 1.05, me[2] + d[2] / h * r }; LayoutStart(L, to, laySite, now); }
    else { const std::string say = LayoutGate(layouts_[i], layouts_[i], laySite, now); if (!say.empty()) { ml->Toast(say.c_str()); return; } }
    ml->Toast("It begins. Stay on foot and stand clear");
}
static void MenuDo(const std::string& ask, const double* me, DWORD now) {      // a wish: a letter and numbers
    int a = 0, b = 0; unsigned long long id = 0;
    if (sscanf(ask.c_str(), "o %d %d", &a, &b) == 2 && a >= 0 && a < (int)(sizeof OPTROWS / sizeof *OPTROWS) && b >= 0 && b < 5 && OPTROWS[a].pick[2 * b]) { if (!OPTROWS[a].host || isHost) { ml->SetSetting(OPTROWS[a].mod, OPTROWS[a].name, OPTROWS[a].pick[2 * b]); if (!strcmp(OPTROWS[a].name, "lights")) lightsOff = b == 1; } }
    else if (sscanf(ask.c_str(), "k %d", &a) == 1 && a >= 0 && a < NKEYS) SetKey(a, KEYROWS[a].def);
    else if (sscanf(ask.c_str(), "n %d", &a) == 1 && a >= 0 && a < NKEYS) SetKey(a, "none");
    else if (ask == "r") { for (int k = 0; k < NKEYS; k++) SetKey(k, KEYROWS[k].def); }
    else if (sscanf(ask.c_str(), "v %d", &a) == 1) KitCards(a);
    else if (sscanf(ask.c_str(), "c %llu %d", &id, &a) == 2 && isHost) { static void (*f)(unsigned long long, int); if (!f) f = (void (*)(unsigned long long, int))kit_("STL_CrewSetV1"); if (f) f(id, a); }
    else if (ask.size() > 2 && ask[0] == 'p') { const std::string n = ask.substr(2); auto k = devKind.find(n); if (k == devKind.end() || k->second != 'N' || !(isHost || shared) || mine() < 1) return; auto d = dev.find(n); AcquireSRWLockExclusive(&panelLock); panel = PanelView(); panel.open = true; panel.kind = 'N'; panel.name = n; panel.payload = d == dev.end() ? usualOf('N') : d->second; memcpy(panelAt, me, sizeof panelAt); ReleaseSRWLockExclusive(&panelLock); }
    else if (ask.size() > 2 && ask[0] == 'l' && isHost) LayoutDo(ask, me, now);
    (void)now;
}
static bool MenuTick(bool key, const double* me, DWORD now) {
    static DWORD last, first; static bool told; GuideRecall(); if (!first) first = now; char kn[24] = "";
    if (!told && now - first > 45000) { told = true; if (guideMarks.find('1') == std::string::npos) { char b[96]; ml->KeyName(MOD, "menu", kn, sizeof kn); snprintf(b, sizeof b, "New here? %s opens the menu with the site guide", kn); ml->Toast(b); } }
    std::vector<std::string> ask; int hit = -1; bool fill = false;
    AcquireSRWLockExclusive(&panelLock); bool open = panel.open && panel.kind == 'T';
    if (open) {
        Menu& m = panel.menu; if (panel.changed) { panel.changed = false; guideAt = atoi(panel.payload.c_str()); } hit = panel.hit; panel.hit = -1; ask.swap(m.ask); menuTab = m.tab; static int was = -1; if (m.capture != was) was = m.capture, readyToPress = false;
        if (m.capture >= 0 && m.capture < NKEYS) { const std::string c = Caught(); if (c == "esc") m.capture = -1, keysQuiet = now + 500; else if (!c.empty()) { const int k = m.capture; m.capture = -1; SetKey(k, c); keysQuiet = now + 700; fill = true; } key = false; }
        if (panel.closed || key) { panel.open = false; open = false; key = false; ml->FreeMouse(MOD, 0); }
    } else if (key && panel.open) panel.open = false, ml->FreeMouse(MOD, 0);
    ReleaseSRWLockExclusive(&panelLock);
    if (open) QuietKit(400); if (!open && !key && now - last < 3000) return false;
    for (auto& a : ask) { MenuDo(a, me, now); fill = true; if (a[0] == 'p') return true; }
    bool fresh = false; if (hit >= 0 && hit < (int)guideMarks.size()) guideMarks[hit] = guideMarks[hit] == '1' ? '0' : '1', fresh = true;
    if (now - last > 1000 || key || fresh) { last = now; size_t n = 0; for (auto& c : Guide()) for (auto& s : c.steps) { if (guideMarks[n] == '0' && *s.count && have(s.count) + 0.001 >= s.need) guideMarks[n] = '1', fresh = true; n++; } if (fresh) LongSet(ml, MOD, "guide_done", guideMarks); }
    if (key) {
        if (!panelSeen || now - panelSeen > 1500) { ml->Toast("The menu needs the Mod Loader's windows"); return false; }
        OthersKeys(); LayoutsFind(); AcquireSRWLockExclusive(&panelLock); panel = PanelView(); panel.open = true; panel.kind = 'T'; panel.name = "menu"; panel.hit = -1; panel.payload = std::to_string(guideAt); panel.menu.tab = menuTab; ReleaseSRWLockExclusive(&panelLock); ml->FreeMouse(MOD, 1); open = fill = true;
    }
    if (open) { AcquireSRWLockExclusive(&panelLock); panel.marks = guideMarks; if (fill || now - menuFilled > 500) { menuFilled = now; static const char* const K[5] = { "bolt", "take", "next", "back", "menu" }; for (int j = 0; j < 5; j++) { ml->KeyName(MOD, K[j], kn, sizeof kn); panel.keys[j] = kn; } MenuFill(panel.menu); } ReleaseSRWLockExclusive(&panelLock); }
    return open;
}
