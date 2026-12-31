// What is to be heard on the site, and how others make themselves heard. sound.h plays it
static const struct { const char* id; const char* clip; float loud; double up; } HUMS[] = { { "stl_crusher", "crusher", 1, 2 }, { "stl_screen", "screen", 1, 2 }, { "stl_belt", "belt", 1, 1 }, { "stl_incline", "belt", 1, 3 }, { "stl_cv24", "belt", 1, 1 }, { "stl_cv12", "belt", 1, 1 }, { "stl_cv6", "belt", .8f, 1 }, { "stl_cvr", "belt", 1, 2 }, { "stl_load", "belt", 1.2f, 2 },
    { "stl_stk", "belt", 1.2f, 4 }, { "stl_stkb", "belt", 1.5f, 5 }, { "stl_winder", "winder", 1, 2 }, { "stl_pump", "pump", 1, 1 }, { "stl_chip", "crusher", .7f, 1.5 }, { "stl_sort", "screen", .7f, 3 }, { "stl_sell", "belt", 1, 2 }, { "stl_mill", "mill", 1, 3 }, { "stl_fab", "shop", 1, 2 }, { "stl_cast", "screen", .5f, 1.5 }, { "stl_press", "crusher", .6f, 2 },
    { "stl_pjack", "pump", 1.1f, 2 }, { "stl_oheat", "flame", .9f, 3 }, { "stl_orack", "pump", .5f, 1 }, { "stl_odep", "pump", .6f, 1 }, { "stl_oburn", "flame", 1, 1 }, { "stl_lo_l", "hum", 1, 3 }, { "stl_lo2_l", "hum", 1.3f, 3 } };
static bool ambience = true;
static void Hums(int n) {                                           // once a second, from what runs
    std::vector<SndLoop> L; auto add = [&](const std::string& key, const char* clip, const double* at, double up, float loud) { SndLoop q; q.key = key; q.clip = clip; memcpy(q.at, at, sizeof q.at); q.at[1] += up; q.gain = loud; L.push_back(q); };
    for (auto& q : nodes) {
        const User* u = q.user ? q.user : q.gen; if (u && u->sound) { const bool runs = q.gen ? q.wired && q.mw > 0 : q.on && shareOf(q.name, u) > 0; if (runs && *u->sound) add(q.name, u->sound, q.at, 1.5, (float)u->loud); continue; }
        if (q.user && q.on) { for (auto& h : HUMS) if (!strcmp(h.id, q.user->id)) { add(q.name, h.clip, q.at, h.up, h.loud); break; } }
        else if (q.kind == K_GENSET && busy_.count(q.name)) add(q.name, "diesel", q.at, 1.5, 1);
        else if (q.kind == K_STEAM && q.mw > 0.01) add(q.name, "steam", q.at, 2, 1);
        else if (q.kind == K_WIND && q.mw > 0.01) { add(q.name, "blades", all[q.i].at, 0, (float)std::min(1.2, .5 + q.mw / 4)); }
        else if ((q.kind == K_HYDRO || q.kind == K_WHEEL) && q.mw > 0.001) add(q.name, "water", q.at, 1, q.kind == K_HYDRO ? 1.2f : .9f);
        else if ((q.kind == K_TRAFO || q.kind == K_MTRAFO) && q.wired) add(q.name, "hum", q.at, 1.5, 1);
    }
    for (auto& s : stand) { if (flameOn.count(s.name)) add(s.name + "!", "flame", s.at, 6, 1); if (busy_.count(s.name) && (!strcmp(s.id, "stl_bin") || loLegs(s.id) || !strcmp(s.id, "stl_stkb") || !strcmp(s.id, "stl_lo_t") || !strcmp(s.id, "stl_lo2_t"))) { double w[3] = { s.at[0], s.at[1], s.at[2] }; if (!strcmp(s.id, "stl_stkb")) { const double head[3] = { 0, 4, 15.1 }; SB_World(s.at, s.yaw, head, w); } add(s.name + ">", "pour", w, 2, 1); } }
    for (size_t k = 0; k < hvLive.size(); k++) add("hv" + std::to_string(k), "corona", hvLive[k].data(), 0.4, 1);
    if (ambience) add("wind", "wind", eye_, 0, 1);
    static const struct { const char* id; double half, high; float left, dull; } QUIET[] = { { "stl_m_wall_a", 3.95, 4.3, .13f, .16f }, { "stl_m_wall_a4", 1.95, 4.3, .13f, .16f }, { "stl_snd", 3.1, 4.05, .16f, .2f }, { "stl_m_wall", 3.95, 4.3, .5f, .45f }, { "stl_m_win", 3.95, 4.3, .55f, .5f }, { "stl_m_glass", 3.95, 4.3, .55f, .5f }, { "stl_m_door", 3.95, 4.3, .5f, .45f }, { "stl_m_wall4", 1.95, 4.3, .5f, .45f }, { "stl_m_win4", 1.95, 4.3, .55f, .5f }, { "stl_m_door4", 1.95, 4.3, .5f, .45f }, { "stl_wall_side", 3, 3, .5f, .45f }, { "stl_wall_end", 7.4, 3, .5f, .45f } };
    static std::unordered_map<std::string, int> which; if (which.empty()) for (int k = 0; k < (int)(sizeof QUIET / sizeof *QUIET); k++) which[QUIET[k].id] = k;
    std::vector<SndWall> W; for (int i = 0; i < n; i++) { if (all[i].moving) continue; auto q = which.find(all[i].id); if (q == which.end()) continue; auto& d = QUIET[q->second]; SndWall w; memcpy(w.at, all[i].at, sizeof w.at); w.ux = cos(all[i].yaw); w.uz = -sin(all[i].yaw); w.half = d.half; w.high = d.high; w.left = d.left; w.dull = d.dull; W.push_back(w); } SndWalls(W);
    SndLoops(L);
}
// signals: what happened, from the host's game to every guest's (key "!number" in the table)
struct Cue { unsigned no; std::string clip; double at[3]; DWORD when; double gain; }; static std::vector<Cue> cues; static SRWLOCK cueLock = SRWLOCK_INIT; static unsigned cueNo, cueSeen; static bool cueMet;
static void CueAt(const char* clip, const double* at, double gain = 1) { AcquireSRWLockExclusive(&cueLock); Cue c; c.no = ++cueNo; c.clip = clip; memcpy(c.at, at, sizeof c.at); c.when = GetTickCount(); c.gain = gain; cues.push_back(c); if (cues.size() > 20) cues.erase(cues.begin()); ReleaseSRWLockExclusive(&cueLock); SndPlay(clip, at, gain); }
static void CueTable(Table& T) { const DWORD now = GetTickCount(); char b[160]; AcquireSRWLockExclusive(&cueLock); cues.erase(std::remove_if(cues.begin(), cues.end(), [&](const Cue& c) { return now - c.when > 5000; }), cues.end()); for (auto& c : cues) { snprintf(b, sizeof b, "%.40s %.1f %.1f %.1f %.2f", c.clip.c_str(), c.at[0], c.at[1], c.at[2], c.gain); T["!" + std::to_string(c.no)] = b; } ReleaseSRWLockExclusive(&cueLock); }
static void CueTake(const Table& T) { unsigned top = cueSeen; for (auto& e : T) if (e.first[0] == '!') { const unsigned no = (unsigned)strtoul(e.first.c_str() + 1, 0, 10); if (no <= cueSeen) continue; top = std::max(top, no); char c[48]; double w[3], g = 1; if (cueMet && sscanf(e.second.c_str(), "%47s %lf %lf %lf %lf", c, w, w + 1, w + 2, &g) >= 4) SndPlay(c, w, std::max(0.0, std::min(2.0, g))); } cueSeen = top; cueMet = true; }      // those from before you came are not for you
// what other mods say of their machines, for the guests
static void ShareTable(Table& T) { const DWORD now = GetTickCount(); char b[16]; AcquireSRWLockShared(&shareLock); for (auto& s : shares) if ((int)(s.second.till - now) > 0) { snprintf(b, sizeof b, "%.2f", s.second.share); T["%" + s.first] = b; } ReleaseSRWLockShared(&shareLock); }
static void ShareTake(const Table& T) { std::map<std::string, Share_> s; const DWORD t = GetTickCount() + 5000; for (auto& e : T) if (e.first[0] == '%') s[e.first.substr(1)] = { std::max(0.0, std::min(1.0, atof(e.second.c_str()))), t ? t : 1 }; AcquireSRWLockExclusive(&shareLock); shares.swap(s); ReleaseSRWLockExclusive(&shareLock); }
// a bird now and then: one call from somewhere round you, at times a second one that answers, then nothing for a good while. None beside running machines
static void Birds(DWORD now) {
    static unsigned r = 0; if (!r) r = now * 2654435761u | 1; auto rnd = [&](double a, double b) { r = r * 1103515245u + 12345u; return a + (b - a) * ((r >> 16) % 1000) / 999.0; };
    static DWORD next, till; static int last, again; static double at[3]; if (!next) next = now + (DWORD)rnd(8000, 25000); if ((int)(next - now) > 0) return; if (till && now - next > 60000) { next = 0; till = 0; return; } till = 1;
    const bool answer = again > 0; int k = last; if (!answer) { while (k == last) k = 1 + (int)rnd(0, 7.99); again = rnd(0, 1) < .35 ? 1 : 0; } else again--;
    AcquireSRWLockShared(&sndLock); const double e[3] = { sndEar[0], sndEar[1], sndEar[2] }; const float loud = sndBusy; ReleaseSRWLockShared(&sndLock);
    const double w = rnd(0, 2 * PI), d = answer ? rnd(35, 60) : rnd(22, 55); at[0] = e[0] + d * cos(w); at[1] = e[1] + rnd(3, 9); at[2] = e[2] + d * sin(w); last = k; char n[8]; snprintf(n, sizeof n, "bird%d", k); if (loud < 0.05f) SndPlay(n, at, rnd(.55, 1));
    next = now + (DWORD)(again ? rnd(2500, 6000) : rnd(0, 1) < .25 ? rnd(60000, 130000) : rnd(18000, 60000)); if (!next) next = 1;
}
static void SoundTick(uintptr_t site, DWORD now) {             // every tick
    static uintptr_t of; if (of != site) { of = site; SndForget(); cueSeen = 0; cueMet = false; } static DWORD read_; static float vol = .75f; if (!read_ || now - read_ > 500) { read_ = now ? now : 1; char v[16] = ""; ml->Setting(MOD, "volume", v, sizeof v); const double q = atof(v); vol = *v && std::isfinite(q) ? (float)std::max(0.0, std::min(100.0, q)) / 100 : .75f; v[0] = 0; ml->Setting(MOD, "ambience", v, sizeof v); ambience = strcmp(v, "off") != 0; }
    SndStart(); SndTick(now, vol); if (ambience && vol > 0) Birds(now); if (!sndEarAt || now - sndEarAt > 250) { double me[3]; if (ml->PlayerPos(site, me)) { me[1] += 1.6; static double d[3]; static int (*look)(double*, double*); if (!look) look = (int (*)(double*, double*))kit_("STL_LookV1"); double e[3]; SndEar(me, look && look(e, d) ? d : NULL, now); } }
}
// ---- for other mods: modders/steel_kit_api.h. From any thread
#define HEAR(type) extern "C" __declspec(dllexport) type
HEAR(int) STLG_SoundV1(const char* name, const double at[3], double gain, int delay_ms) { if (!at || !sndOk(name)) return 0; SndPlay(sndTake(name).c_str(), at, gain, delay_ms); return 1; }
HEAR(int) STLG_CueV1(const char* name, const double at[3], double gain) { if (!at || !sndOk(name)) return 0; CueAt(sndTake(name).c_str(), at, gain); return 1; }      // here, and in the game of everybody who is on this site
HEAR(int) STLG_LoopV1(const char* key, const char* name, const double at[3], double gain) { if (!at || !key || strlen(key) > 90 || !sndOk(name)) return 0; SndHold(key, name, at, gain, GetTickCount()); return 1; }
HEAR(int) STLG_RunV1(const char* name, double share, int ms) {
    if (!name || strlen(name) > 90 || !std::isfinite(share)) return 0; const DWORD t = GetTickCount() + (DWORD)std::max(0, std::min(600000, ms)); AcquireSRWLockExclusive(&shareLock); if (shares.size() > 4000) shares.clear(); shares[name] = { std::max(0.0, std::min(1.0, share)), t ? t : 1 }; ReleaseSRWLockExclusive(&shareLock); return 1;
}
static std::string luaText(void* L, int k) { size_t n = 0; const char* s = ml->luau->checklstring(L, k, &n); return s ? std::string(s, std::min<size_t>(n, 200)) : std::string(); }
static int LuaSound(void* L) { int r = 0; { const std::string s = luaText(L, 1); const double w[3] = { luaNum(L, 2, 0), luaNum(L, 3, 0), luaNum(L, 4, 0) }; r = STLG_SoundV1(s.c_str(), w, luaNum(L, 5, 1), 0); } ml->luau->pushinteger(L, r); return 1; }
static int LuaLoop(void* L) { int r = 0; { const std::string k = luaText(L, 1), s = luaText(L, 2); const double w[3] = { luaNum(L, 3, 0), luaNum(L, 4, 0), luaNum(L, 5, 0) }; r = STLG_LoopV1(k.c_str(), s.c_str(), w, luaNum(L, 6, 1)); } ml->luau->pushinteger(L, r); return 1; }
static int LuaRun(void* L) { int r = 0; { const std::string k = luaText(L, 1); r = STLG_RunV1(k.c_str(), luaNum(L, 2, 1), (int)(1000 * std::max(0.0, std::min(600.0, luaNum(L, 3, 5))))); } ml->luau->pushinteger(L, r); return 1; }
