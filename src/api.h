// What other mods may ask: modders/steel_kit_api.h describes it. A copy is made once a second and answers from that, so it does not matter which thread asks.
// Nothing in here may ever change its shape: a new need gets a new function
#include "../modders/steel_kit_api.h"
static SRWLOCK apiLock = SRWLOCK_INIT; static DWORD apiHold;
struct ApiPiece { std::string id, name; double at[3]; float yaw; bool bolted; };
static std::vector<ApiPiece> apiPieces; static std::vector<STLBoardV1> apiBoards; static std::vector<STLMachineV1> apiMachines; static std::map<std::string, double> apiCounts; static std::vector<STLEventV1> apiEvents; static unsigned apiNumber; static double truckTonnes;
static void put_c(char* o, size_t n, const std::string& s) { snprintf(o, n, "%s", s.c_str()); }
static void ApiEvent(const char* kind, const std::string& who, const std::string& what, double amount) {      // from anywhere, also while another lock is held
    double at_[3]; bool is_ = false;     AcquireSRWLockExclusive(&apiLock); STLEventV1 e; memset(&e, 0, sizeof e); e.number = ++apiNumber; put_c(e.kind, sizeof e.kind, kind); put_c(e.who, sizeof e.who, who); put_c(e.what, sizeof e.what, what); e.amount = amount; apiEvents.push_back(e); if (apiEvents.size() > 200) apiEvents.erase(apiEvents.begin()); for (auto& p : apiPieces) if (p.id.size() && p.name == who) { memcpy(at_, p.at, sizeof at_); is_ = true; break; } if (!strcmp(kind, "truck_loaded") || !strcmp(kind, "box_loaded")) truckTonnes += amount; ReleaseSRWLockExclusive(&apiLock);
    const char* clip = !strcmp(kind, "truck_loaded") || !strcmp(kind, "box_loaded") ? "horn" : !strcmp(kind, "scale_load") ? "beep" : !strcmp(kind, "part_made") || !strcmp(kind, "plan_finished") ? "chime" : 0; if (is_ && clip) CueAt(clip, at_);
}
static bool planTurned(const char* id, double built, double planned) { return strncmp(id, "stl_m_", 6) || !strstr(id, "_c") || strstr(id, "_col") || fabs(remainder(built - planned, 2 * PLAN_PI)) < 0.3; }      // half a bay, turned as the plan has it
static void Api(int n) {                                       // once a second, after everything else
    std::vector<ApiPiece> P; std::map<std::string, double> C; for (int i = 0; i < n; i++) if (!all[i].moving && ours(all[i].id)) { ApiPiece p; p.id = all[i].id; p.name = all[i].name; memcpy(p.at, all[i].at, sizeof p.at); p.yaw = all[i].yaw; p.bolted = bolted(all[i].name) != 0; if (p.bolted) C["piece:" + p.id]++; P.push_back(p); }
    std::vector<STLBoardV1> B; AcquireSRWLockShared(&planLock); for (auto& q : sitePlans) { STLBoardV1 b; memset(&b, 0, sizeof b); put_c(b.name, sizeof b.name, q.first); put_c(b.set, sizeof b.set, q.second.set); put_c(b.title, sizeof b.title, q.second.plan.title); put_c(b.next, sizeof b.next, q.second.say); memcpy(b.at, q.second.at, sizeof b.at); b.yaw = q.second.yaw; b.placed = q.second.anchored; b.pieces = (int)q.second.plan.pieces.size(); b.standing = b.pieces - std::max(0, q.second.left); B.push_back(b); } ReleaseSRWLockShared(&planLock);
    std::vector<STLMachineV1> M; for (auto& q : nodes) if (q.user && !light(q)) { STLMachineV1 m; memset(&m, 0, sizeof m); put_c(m.name, sizeof m.name, q.name); put_c(m.id, sizeof m.id, q.user->id); put_c(m.what, sizeof m.what, q.user->what); memcpy(m.at, q.at, sizeof m.at); m.yaw = q.yaw; m.running = q.on; if (!q.on) put_c(m.why, sizeof m.why, noPower(q.name)); M.push_back(m); }
    for (auto& q : nodes) if (q.gen) { STLMachineV1 m; memset(&m, 0, sizeof m); put_c(m.name, sizeof m.name, q.name); put_c(m.id, sizeof m.id, q.gen->id); put_c(m.what, sizeof m.what, q.gen->what); memcpy(m.at, q.at, sizeof m.at); m.yaw = q.yaw; m.running = q.wired && q.mw > 0; if (!q.wired) put_c(m.why, sizeof m.why, "No cable"); M.push_back(m); }
    C["loads"] = loadsWeighed; C["tonnes"] = tonnesWeighed; C["steel"] = steelMade; C["parts"] = partsMade; C["gravel"] = gravelDone; C["mined"] = minedDone; C["logs"] = logsDone; C["oil"] = oilSold; C["oil_trucked"] = oilTrucked; C["fuel"] = fuelMade; C["coal"] = coalMade;
    C["mw_making"] = now_.wind + now_.solar + now_.hydro + now_.steam + now_.genset + now_.other; C["mw_using"] = now_.used; C["mw_selling"] = now_.sold; C["income"] = now_.perMin;
    AcquireSRWLockExclusive(&apiLock); C["truck_tonnes"] = truckTonnes; apiPieces.swap(P); apiBoards.swap(B); apiMachines.swap(M); apiCounts.swap(C); ReleaseSRWLockExclusive(&apiLock);
}
static bool apiHeld() { return apiHold && (int)(apiHold - GetTickCount()) > 0; }
static bool apiPlan(const char* set, Plan* out) {              // under apiLock: the last one drawn is kept, since its pieces are asked one by one
    static std::string last; static Plan P; if (!set || strlen(set) > 60) return false; for (const char* c = set; *c; c++) if (!strchr("0123456789~", *c)) return false; if (!*set) return false;
    if (last != set) P = Layout(PlanOf(Fields(set, 10))), last = set; *out = P; return !P.pieces.empty();
}
#define API(type) extern "C" __declspec(dllexport) type
API(int) STLG_PlanV1(const char* set, STLPlanV1* o) {
    if (!o) return 0; memset(o, 0, sizeof *o); AcquireSRWLockExclusive(&apiLock); Plan P; const bool ok = apiPlan(set, &P); ReleaseSRWLockExclusive(&apiLock); if (!ok) return 0;
    put_c(o->title, sizeof o->title, P.title); put_c(o->pour, sizeof o->pour, P.pour); if (P.heaviest) put_c(o->heaviest, sizeof o->heaviest, P.heaviest->name); o->pieces = (int)P.pieces.size(); o->steps = (int)P.steps.size(); o->price = P.usd; o->concrete_m3 = P.concrete; o->heaviest_kg = P.heavy; o->x0 = P.x0; o->x1 = P.x1; o->z0 = P.z0; o->z1 = P.z1; return 1;
}
API(int) STLG_PlanPieceV1(const char* set, int k, STLPlanPieceV1* o) {
    if (!o) return 0; memset(o, 0, sizeof *o); AcquireSRWLockExclusive(&apiLock); Plan P; const bool ok = apiPlan(set, &P); ReleaseSRWLockExclusive(&apiLock); if (!ok || k < 0 || k >= (int)P.pieces.size()) return 0;
    const PlanPiece& p = P.pieces[k]; put_c(o->id, sizeof o->id, p.part->id); put_c(o->name, sizeof o->name, p.part->name); memcpy(o->at, p.p, sizeof o->at); o->yaw = p.yaw; o->step = p.step; o->price = p.part->usd; o->kg = p.part->kg; o->bolts = p.step && p.part->bolts; return 1;
}
API(int) STLG_PlanStepV1(const char* set, int k, char* o, int n) { if (!o || n < 1) return 0; *o = 0; AcquireSRWLockExclusive(&apiLock); Plan P; const bool ok = apiPlan(set, &P); ReleaseSRWLockExclusive(&apiLock); if (!ok || k < 0 || k >= (int)P.steps.size()) return 0; put_c(o, n, P.steps[k]); return 1; }
API(int) STLG_PlanCheckV1(const char* set, const double at[3], double yaw, unsigned char* done_, int most) {
    if (!at) return -1; AcquireSRWLockExclusive(&apiLock); Plan P; const bool ok = apiPlan(set, &P); int full = 0;
    if (ok) for (size_t k = 0; k < P.pieces.size(); k++) { const PlanPiece& p = P.pieces[k]; double w[3]; SB_World(at, (float)yaw, p.p, w); int is = 0; for (auto& q : apiPieces) if (planSame(q.id.c_str(), p.part->id) && hypot(q.at[0] - w[0], q.at[2] - w[2]) < 0.6 && fabs(q.at[1] - w[1]) < 0.8 && planTurned(q.id.c_str(), q.yaw, yaw + p.yaw)) { is = q.bolted || !p.step || !p.part->bolts ? 2 : 1; if (is == 2) break; } full += is == 2; if (done_ && (int)k < most) done_[k] = (unsigned char)is; }
    ReleaseSRWLockExclusive(&apiLock); return ok ? full : -1;
}
template <class T> static int apiAt(const std::vector<T>& v, int k, T* o) { AcquireSRWLockShared(&apiLock); const bool ok = o && k >= 0 && k < (int)v.size(); if (ok) *o = v[k]; ReleaseSRWLockShared(&apiLock); return ok; }
API(int) STLG_BoardV1(int k, STLBoardV1* o) { return apiAt(apiBoards, k, o); }
API(int) STLG_MachineV1(int k, STLMachineV1* o) { return apiAt(apiMachines, k, o); }
API(double) STLG_CountV1(const char* what) { if (!what) return -1; AcquireSRWLockShared(&apiLock); auto q = apiCounts.find(what); const double v = q != apiCounts.end() ? q->second : !strncmp(what, "piece:", 6) && ours(what + 6) ? 0 : -1; ReleaseSRWLockShared(&apiLock); return v; }
API(int) STLG_EventV1(unsigned after, STLEventV1* o) {
    if (!o) return 0; memset(o, 0, sizeof *o); AcquireSRWLockShared(&apiLock); int is = 0; if (after == ~0u) o->number = apiNumber; else for (auto& e : apiEvents) if (e.number > after) { *o = e; is = 1; break; } ReleaseSRWLockShared(&apiLock); return is;
}
API(void) STLG_HoldContractsV1(int ms) { const DWORD t = GetTickCount() + (DWORD)std::max(0, std::min(60000, ms)); apiHold = t ? t : 1; }
API(int) STLG_VersionV1(void) { return 10221; }               // 1.2.21
static int LuaRunning(void* L) { int r = -1; { const std::string n = luaText(L, 1); AcquireSRWLockShared(&apiLock); for (auto& m : apiMachines) if (n == m.name) { r = m.running; break; } ReleaseSRWLockShared(&apiLock); } if (r < 0) ml->luau->pushnil(L); else ml->luau->pushinteger(L, r); return 1; }
static int LuaBolted(void* L) { int r = 0; { const std::string n = luaText(L, 1); AcquireSRWLockShared(&apiLock); for (auto& p : apiPieces) if (p.name == n) { r = p.bolted; break; } ReleaseSRWLockShared(&apiLock); } ml->luau->pushinteger(L, r); return 1; }
static int LuaCount(void* L) { double r; { const std::string n = luaText(L, 1); r = STLG_CountV1(n.c_str()); } ml->luau->pushnumber(L, r); return 1; }
