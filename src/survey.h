// Finding oil. The survey trailer tells how much lies under it and which way it gets better. Every reading stays as a flag, here and in
// the settings, the same for all players. The ground is the one of Rich() in oil.h. The trailer's own script keeps the time.
struct Flag { int x, z; };                                     // decimetres
static std::vector<Flag> flags, shots; static SRWLOCK flagLock = SRWLOCK_INIT;      // shots: read in a script, taken in by the next tick
static const double KNOWN = 10, PAD_REACH = 30; static const size_t FLAGS_MOST = 60;
static DWORD padUntil; static bool prospecting = true; static std::string flagsKept = "?";
static bool nearFlag(double x, double z, double reach) { AcquireSRWLockShared(&flagLock); bool any = false; for (auto* l : { &flags, &shots }) for (auto& f : *l) any |= hypot(f.x / 10.0 - x, f.z / 10.0 - z) <= reach; ReleaseSRWLockShared(&flagLock); return any; }
static void PutFlag(const Flag& f) {                           // a new one takes the place of what stood within 4 m; the oldest goes when there are too many
    AcquireSRWLockExclusive(&flagLock); for (size_t k = 0; k < flags.size();) if (hypot(flags[k].x - f.x, flags[k].z - f.z) < 40) flags.erase(flags.begin() + k); else k++;
    flags.push_back(f); if (flags.size() > FLAGS_MOST) flags.erase(flags.begin()); ReleaseSRWLockExclusive(&flagLock);
}
static void KeepFlags() { std::string o; char b[40]; for (auto& f : flags) { snprintf(b, sizeof b, "%s%d %d", o.empty() ? "" : ",", f.x, f.z); o += b; } if (o.empty()) o = "none"; if (o != flagsKept) { flagsKept = o; LongSet(ml, MOD, "flags", o); } }
static void RecallFlags() {
    const std::string s = LongGet(ml, MOD, "flags") + ","; std::vector<Flag> v; for (size_t a = 0, b; (b = s.find(',', a)) != std::string::npos; a = b + 1) { int x, z; if (sscanf(s.substr(a, b - a).c_str(), " %d %d", &x, &z) == 2 && v.size() < FLAGS_MOST) v.push_back({ x, z }); }
    AcquireSRWLockExclusive(&flagLock); flags.swap(v); shots.clear(); ReleaseSRWLockExclusive(&flagLock);
}
// what is known of the oil under a place: the line of a well pad's card
static void OilKnown(double x, double z, char* out, size_t n) {
    const double r = Rich(x, z); if (!prospecting || nearFlag(x, z, PAD_REACH)) snprintf(out, n, "Oil here: %s, %.1f m3 a minute", richName(r), WELL * r); else snprintf(out, n, "Unknown ground. Bring the survey trailer here");
}
static const char* wayTo(double x, double z, double fx, double fz) {      // which way it gets better, seen from the driver's seat
    static const char* const WAY[] = { "ahead", "ahead to the left", "to the left", "behind to the left", "behind", "behind to the right", "to the right", "ahead to the right" };
    const double l = std::max(1e-6, hypot(fx, fz)); fx /= l; fz /= l; const double here = Rich(x, z); double best = here + 0.04; const char* w = 0;
    for (int k = 0; k < 8; k++) { const double a = k * 0.785398163397, dx = fx * cos(a) + fz * sin(a), dz = fz * cos(a) - fx * sin(a), r = Rich(x + 40 * dx, z + 40 * dz); if (r > best) best = r, w = WAY[k]; } return w;      // left of forward (fx, fz) is (fz, -fx)
}
static std::string Reading(double x, double z, double fx, double fz, bool keep) {
    if (keep) { AcquireSRWLockExclusive(&flagLock); if (shots.size() < 20) shots.push_back({ (int)lround(x * 10), (int)lround(z * 10) }); ReleaseSRWLockExclusive(&flagLock); }
    const double r = Rich(x, z); const char* w = wayTo(x, z, fx, fz); char b[160]; snprintf(b, sizeof b, "Oil here: %s, %.1f m3 a minute. %s%s", richName(r), WELL * r, w ? "Better " : "No better ground close by", w ? w : ""); return b;
}
static double luaNum(void* L, int k, double none) { return ml->luau->type(L, k) == 3 ? ml->luau->checknumber(L, k) : none; }
static int LuaKnown(void* L) { if (nearFlag(luaNum(L, 1, 1e9), luaNum(L, 2, 1e9), KNOWN)) ml->luau->pushinteger(L, 1); else ml->luau->pushnil(L); return 1; }
static int LuaSurvey(void* L) {
    char out[192]; { const std::string s = Reading(luaNum(L, 1, 0), luaNum(L, 2, 0), luaNum(L, 3, 0), luaNum(L, 4, 1), luaNum(L, 5, 0) > 0.5); snprintf(out, sizeof out, "%s", s.c_str()); } ml->luau->pushstring(L, out); return 1;
}
// the k-th flag to show, the nearest first: only to who is at the trailer or has a well pad in hand
static bool ShowFlag(int k, double px, double pz, double tx, double tz, double* x, double* z, char* text, size_t n) {
    static std::vector<std::pair<double, Flag>> near_; if (k < 1 || k > 20) return false;
    if (k == 1) {
        near_.clear(); if (!((int)(padUntil - GetTickCount()) > 0) && hypot(px - tx, pz - tz) > 15) return false;
        AcquireSRWLockShared(&flagLock); for (auto& f : flags) near_.push_back({ hypot(f.x / 10.0 - px, f.z / 10.0 - pz), f }); ReleaseSRWLockShared(&flagLock); std::sort(near_.begin(), near_.end(), [](const std::pair<double, Flag>& a, const std::pair<double, Flag>& b) { return a.first < b.first; });
    }
    if (k > (int)near_.size()) return false; const Flag& f = near_[k - 1].second; *x = f.x / 10.0; *z = f.z / 10.0; const double r = Rich(*x, *z); char w[16]; snprintf(w, sizeof w, "%s", richName(r)); w[0] = (char)toupper(w[0]);
    snprintf(text, n, "%s: %.1f", w, WELL * r); return true;
}
static int LuaFlag(void* L) {
    const MLLuau* l = ml->luau; double x, z; char t[64]; if (!ShowFlag((int)luaNum(L, 1, 0), luaNum(L, 2, 1e9), luaNum(L, 3, 1e9), luaNum(L, 4, 0), luaNum(L, 5, 0), &x, &z, t, sizeof t)) { l->pushnil(L); return 1; }
    l->pushnumber(L, x); l->pushnumber(L, z); l->pushstring(L, t); return 3;
}
// every tick: what the scripts brought in. The host keeps it, a guest sends it there
static void TakeShots(bool host) {
    std::vector<Flag> v; AcquireSRWLockExclusive(&flagLock); v.swap(shots); ReleaseSRWLockExclusive(&flagLock);
    for (auto& f : v) if (host) { PutFlag(f); KeepFlags(); ml->Log(MOD, "survey: reading at %.1f %.1f", f.x / 10.0, f.z / 10.0); }
        else { char b[64]; snprintf(b, sizeof b, "S %d %d", f.x, f.z); if (!link_.Ask(b)) ml->Toast("The host's game does not answer: this reading is not kept"); }
}
static bool HearShot(const std::string& t) { int x, z; if (sscanf(t.c_str(), "S %d %d", &x, &z) != 2 || x > 1000000 || x < -1000000 || z > 1000000 || z < -1000000) return false; PutFlag({ x, z }); KeepFlags(); return true; }
static double SurveyCount() { return (double)flags.size(); }
