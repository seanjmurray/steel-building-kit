// For the showcase starter (folder stl_demo, never part of a release): its script says what stands where, one piece after the other. This sets down
// what the loader's spawner brought. The script asks again each tick: 0 order one, 1 on its way, 2 it stands there, -1 not here
struct PlaceAsk { std::string id; double at[3]; float yaw; int state; std::set<std::string> before; DWORD asked, put; int puts; std::string name; bool lie; };      // lie: it is only brought, and laid down by the kit. What came to this place before has nothing to do with it
 static PlaceAsk placeAsk; static SRWLOCK placeLock = SRWLOCK_INIT;
static struct { std::string id, why; int state; DWORD at; } placeOrder;
static bool laying_, placeBusy_;      // a layout is being set up: scripts wait. The last one who asked has to wait: another script's piece is on its way
// one piece at a time, whoever asks. Until it is set down, or nobody asks for it any more, everyone else hears "on its way" and nothing of theirs is ordered
static bool placeTaken_(DWORD now) { return laying_ || (!placeAsk.id.empty() && placeAsk.state != 2 && now - placeAsk.asked < 600 && !(placeAsk.puts > 0 && now - placeAsk.put > 250)); }
static int LuaPlace(void* L) {      // a new piece: what was still to be said of the last order no longer matters
    const MLLuau* l = ml->luau; const char* id = l->checklstring(L, 1, 0); const double x = l->checknumber(L, 2), y = l->checknumber(L, 3), z = l->checknumber(L, 4), w = l->checknumber(L, 5); int r = -1;
    if (isHost && id && !strncmp(id, "stl_", 4) && fabs(x) < 1e4 && fabs(y) < 1e4 && fabs(z) < 1e4 && fabs(w) < 100) { AcquireSRWLockExclusive(&placeLock); PlaceAsk& a = placeAsk; const bool other = a.id != id || hypot(hypot(a.at[0] - x, a.at[2] - z), a.at[1] - y) > 0.01; placeBusy_ = laying_ || (other && placeTaken_(GetTickCount())); if (placeBusy_) { ReleaseSRWLockExclusive(&placeLock); l->pushnumber(L, 1); return 1; } if (other) { a = PlaceAsk(); placeOrder.state = 0; a.id = id; a.at[0] = x; a.at[1] = y; a.at[2] = z; a.yaw = (float)w; a.state = 1; } a.asked = GetTickCount(); r = a.state; ReleaseSRWLockExclusive(&placeLock); }
    l->pushnumber(L, r); return 1;
}
static int LuaSent(void* L) { int r = 0; AcquireSRWLockShared(&placeLock); if (!placeBusy_ && placeAsk.state == 1 && placeAsk.puts > 0 && GetTickCount() - placeAsk.put > 250) r = 1; ReleaseSRWLockShared(&placeLock); ml->luau->pushnumber(L, r); return 1; }      // 1: it was set down where it belongs and only has to settle
static void PlaceTick(uintptr_t site) {                        // every tick, on the host
    AcquireSRWLockExclusive(&placeLock); PlaceAsk& a = placeAsk; const DWORD now = GetTickCount();
    if (a.id.empty() || a.state == 2 || now - a.asked > 2000) { ReleaseSRWLockExclusive(&placeLock); return; }
    int n = SB_AllPlaced(site, all, 2048); if (n > 2048) n = 2048; placedN = std::max(0, n); const bool first = a.before.empty(); if (first) a.before.insert("."); static std::map<std::string, std::string> stood; char spot_[96]; snprintf(spot_, sizeof spot_, "%.60s %d %d %d", a.id.c_str(), (int)lround(a.at[0] * 10), (int)lround(a.at[1] * 10), (int)lround(a.at[2] * 10)); int fresh = -1;
    for (int i = 0; i < n; i++) if (a.id == all[i].id) {
        if (!a.lie && !all[i].moving && hypot(all[i].at[0] - a.at[0], all[i].at[2] - a.at[2]) < 0.15 && fabs(all[i].at[1] - a.at[1]) < 0.35) { a.state = 2; stood[spot_] = all[i].name; static void (*again)(const char*); if (!again) again = (void (*)(const char*))kit_("STL_SeeAgainV1"); if (again) again(all[i].name); static void (*pin)(const char*, const char*); if (!pin) pin = (void (*)(const char*, const char*))kit_("STL_PinV1"); if (pin) pin(all[i].name, all[i].id); ReleaseSRWLockExclusive(&placeLock); return; }
        if (first && !a.lie && stood.count(spot_) && stood[spot_] == all[i].name) { fresh = i; ml->Log(MOD, "showcase: %s had left its place by %.2f %.2f %.2f, turned %.0f: put back", all[i].name, all[i].at[0] - a.at[0], all[i].at[1] - a.at[1], all[i].at[2] - a.at[2], remainder(all[i].yaw - a.yaw, 6.283185307179586) * 57.3); continue; }
        if (first) a.before.insert(all[i].name); else if (!a.before.count(all[i].name)) fresh = i; }
    if (first && fresh < 0) a.state = 0; else if (fresh >= 0) { a.state = 1; static void (*leave)(const char*); if (!leave) leave = (void (*)(const char*))kit_("STL_LeaveV1"); if (leave && !a.lie) leave(all[fresh].name); a.name = all[fresh].name; if (!a.put || now - a.put > 1000) { a.put = now ? now : 1; if (!a.lie) stood[spot_] = all[fresh].name; if (!a.lie && !SB_Put(site, all[fresh].machine, a.at, a.yaw)) {      // what is to lie is never set down by CZ Site Build: it would hold it upright from then on. Its body is taken from where it came, as with the pieces of a cut
                static int no; if (no++ < 20) ml->Log(MOD, "showcase: CZ Site Build did not move %s", all[fresh].name); } if (++a.puts == 4) ml->Log(MOD, "showcase: %s stays at %.2f %.2f %.2f, wanted %.2f %.2f %.2f%s", all[fresh].name, all[fresh].at[0], all[fresh].at[1], all[fresh].at[2], a.at[0], a.at[1], a.at[2], all[fresh].moving ? ", in hand" : "");
            if (a.puts >= 6 && !all[fresh].moving) { static std::map<std::string, int> again_; if (again_[spot_]++ < 2) {      // it does not come, whatever is asked: it is left where it lies, and another one is ordered
                ml->Log(MOD, "showcase: %s does not leave the delivery place, another one is ordered", all[fresh].name); static DWORD said; if (!said || now - said > 20000) said = now, ml->Toast("One piece got stuck at the delivery place. Another one is on its way, the stuck one is yours to take away");
                a.before.insert(all[fresh].name); stood.erase(spot_); a.puts = 0; a.put = 0; a.state = 0; } } } }
    ReleaseSRWLockExclusive(&placeLock);
}
// ordering one. The loader's spawner cannot: it leaves out every row CZ Site Build has set to "none", and that is all the pieces there are. So this
// asks the game itself, with the routine the loader uses for a delivery beside you, in the frame, as the loader does. One game build, its bytes checked
struct GameText { const char* p; uint64_t n; char buf[16]; };      // the game's own string: short ones lie inside
static uint8_t* gameAt(uint32_t rva, const char* hex) {
    if (!ml->game_id || strcmp(ml->game_id, "8bc760ee0dcf")) return NULL; uint8_t* f = (uint8_t*)GetModuleHandleW(NULL) + rva; for (int i = 0; hex[2 * i]; i++) { unsigned v; if (sscanf(hex + 2 * i, "%2x", &v) != 1 || f[i] != v) return NULL; } return f;
}
static int GameOrder_(uintptr_t site, const char* id, char* why, int most) {      // >= 0 it came, -1 not, -9 this game cannot be asked
    typedef int (*Beside)(uintptr_t, const GameText*, GameText*, uint32_t); typedef void* (*Catalog)(void*); snprintf(why, most, "this game build cannot be asked");
    const Beside bring = (Beside)gameAt(0xD52C60, "534883ec404989ca4989d34c89c3"); if (!bring) return -9;
    GameText row; memset(&row, 0, sizeof row); row.n = strlen(id); if (row.n < sizeof row.buf) { memcpy(row.buf, id, row.n + 1); row.p = row.buf; } else row.p = id;
    auto ask = [&]() { static GameText no; memset(&no, 0, sizeof no); no.p = no.buf; int k = bring(site, &row, &no, 0); if (k < 0 && no.p && no.n > 11 && no.n < 60 && !memcmp(no.p, "step out of", 11)) {      // in a cab: the routine under it does not ask for that, and the piece does not come to you anyway but to its place
            typedef int (*Under)(uintptr_t, int, const GameText*, GameText*, uint32_t); static const Under under = (Under)gameAt(0x10BAC40, "415741564155415455575653"); const int me = *(const int*)(site + 0x15C14); if (under && me >= 0 && me < 64) { memset(&no, 0, sizeof no); no.p = no.buf; k = under(site, me, &row, &no, 0); } } if (k < 0) snprintf(why, most, "%.*s", no.p && no.n && no.n < 300 ? (int)no.n : 24, no.p && no.n && no.n < 300 ? no.p : "the game gave no reason   "); else *why = 0; return k; };
    static int kind = -1; if (kind < 0) { const int k = ask(); if (k != -1) return k; }      // as the row stands
    char first[160]; snprintf(first, sizeof first, "%s", why); const Catalog list = (Catalog)gameAt(0x5837E0, "4157415641554154555756534881ec68"); if (!list) return -1;
    struct { uint8_t* p; uint64_t n; uint64_t spare[4]; } rows; memset(&rows, 0, sizeof rows); list(&rows); if (!rows.p || rows.n > 8192) return -1;
    for (uint64_t i = 0; i < rows.n; i++) { uint8_t* r = rows.p + 0x20 * i; const char* name = *(const char* const*)r; if (!name || strcmp(name, id)) continue;
        uint16_t* type = (uint16_t*)(r + 0x18); const uint16_t was = *type; static bool said; if (!said) { said = true; ml->Log(MOD, "showcase: the game says of %s, kind %x: %s", id, was, first); }
        if (was == 0x101) return -1; *type = 0x101; const int k = ask(); *type = was; if (k >= 0) kind = 0x101; return k; }      // for this one order an attachment, as mods' items are, then what it was
    snprintf(why, most, "it is not in the game's catalogue"); return -1;
}
static int (*orderBy)(uintptr_t, const char*, char*, int) = &GameOrder_;      // state: 0 none, 1 asked, 2 it came, 3 refused, 4 cannot
static int LuaOrder(void* L) {                                // stl_grid.order(id) -> state, why
    const MLLuau* l = ml->luau; const char* id = l->checklstring(L, 1, 0); int r = 4; std::string why;
    if (isHost && id && !strncmp(id, "stl_", 4)) { AcquireSRWLockExclusive(&placeLock); if (placeBusy_ || laying_) { ReleaseSRWLockExclusive(&placeLock); l->pushnumber(L, 1); l->pushstring(L, ""); return 2; } if (placeOrder.id != id || placeOrder.state == 0) { placeOrder.id = id; placeOrder.why = ""; placeOrder.state = 1; placeOrder.at = GetTickCount(); } r = placeOrder.state; why = placeOrder.why; if (r > 1) placeOrder.state = 0; ReleaseSRWLockExclusive(&placeLock); }
    l->pushnumber(L, r); l->pushstring(L, why.c_str()); return 2;
}
static void OrderFrame(uintptr_t site) {
    std::string id; AcquireSRWLockShared(&placeLock); if (placeOrder.state == 1 && GetTickCount() - placeOrder.at < 3000) id = placeOrder.id; ReleaseSRWLockShared(&placeLock); if (id.empty() || !site || !isHost) return;
    char why[200] = ""; const int k = orderBy(site, id.c_str(), why, sizeof why); static int told; if (k < 0 ? told < 60 : told < 3) { told++; if (k < 0) ml->Log(MOD, "showcase: %s: %s (%d)", id.c_str(), why, k); else ml->Log(MOD, "showcase: %s came, machine %d", id.c_str(), k); }      // the first few, and what fails
    AcquireSRWLockExclusive(&placeLock); if (placeOrder.id == id) { placeOrder.state = k >= 0 ? 2 : k == -9 ? 4 : 3; placeOrder.why = why; } ReleaseSRWLockExclusive(&placeLock);
}
