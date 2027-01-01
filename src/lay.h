// Laying a loose piece down as it is to lie: a column on its side, a wall flat on a stack. CZ Site Build puts a piece down upright and knows its yaw alone; this turns its body, as the pieces of
// a cut are turned (shear.h). Asked by the grid's code for the staging pad (stage.h). The host's game alone does it
struct LayAsk { std::string name; double at[3]; float q[4]; DWORD since; int good; }; static std::vector<LayAsk> lays_; static SRWLOCK layLock = SRWLOCK_INIT;
extern "C" __declspec(dllexport) int STL_LayV1(const char* name, const double at[3], const double q[4]) {      // at: where its own zero comes to lie
    if (!name || guest_) return 0; LayAsk a; a.name = name; a.since = GetTickCount(); a.good = 0; for (int k = 0; k < 3; k++) a.at[k] = at[k]; for (int k = 0; k < 4; k++) a.q[k] = (float)q[k]; leftNow.erase(name);      // ours from now on: left alone, CZ Site Build takes what lies still and stands it up (Sean, 31 Dec: two posts and a roof)
    AcquireSRWLockExclusive(&layLock); lays_.push_back(a); ReleaseSRWLockExclusive(&layLock); return 1;
}
struct LayPose { std::string name; double at[3], R[9]; }; static std::vector<LayPose> poses_; static std::vector<std::pair<std::string, DWORD>> poseAsks_;
extern "C" __declspec(dllexport) int STL_PoseV1(const char* name, double at[3], double R[9]) {      // how a loose piece really lies, learnt a tick after it was first asked for. R: its axes in the world, a row each
    if (!name) return 0; int r = 0; const DWORD now = GetTickCount(); AcquireSRWLockExclusive(&layLock); bool had = false; for (auto& a : poseAsks_) if (a.first == name) a.second = now, had = true; if (!had && poseAsks_.size() < 200) poseAsks_.push_back({ name, now });
    for (auto& p : poses_) if (p.name == name) { memcpy(at, p.at, 24); memcpy(R, p.R, 72); r = 1; break; } ReleaseSRWLockExclusive(&layLock); return r;
}
static void LayTick(uintptr_t site, int n, DWORD now) {
    AcquireSRWLockExclusive(&layLock);
    for (size_t k = 0; k < lays_.size();) {
        LayAsk& a = lays_[k]; const int i = byName(n, a.name); BodyRef r; const TagDef* T = i < 0 ? NULL : tagOf(all[i].id); if (now - a.since > 6000 || (i >= 0 && !T)) { ml->Log(MOD, "lay: %s was not laid down%s", a.name.c_str(), i < 0 ? ", it is not there" : ", its body was not found"); if (i >= 0) SB_Put(site, all[i].machine, a.at, all[i].yaw); lays_.erase(lays_.begin() + k); continue; }
        if (i < 0 || !bodyAny(all[i], &r)) { k++; continue; } if (!readMotion(&r) || !awake_(r)) { rouse(site, all[i], &r); k++; continue; }      // asleep, it would hang where it is laid
        const rg::Q q = { a.q[0], a.q[1], a.q[2], a.q[3] }; const rg::V m = rg::turn(q, { T->mid[0], T->mid[1], T->mid[2] }); const double X[3] = { a.at[0] + m[0], a.at[1] + m[1], a.at[2] + m[2] }; const float V[3] = { 0, 0, 0 };
        if (hypot(hypot(r.pos[0] - X[0], r.pos[2] - X[2]), r.pos[1] - X[1]) < .05 && fabs(r.q[0] * a.q[0] + r.q[1] * a.q[1] + r.q[2] * a.q[2] + r.q[3] * a.q[3]) > .9995 && ++a.good >= 3) { lays_.erase(lays_.begin() + k); continue; }
        if (finder.posBytes == 32) wr(r.at, X, 24); else { const float x[3] = { (float)X[0], (float)X[1], (float)X[2] }; wr(r.at, x, 12); } wr(r.at + finder.posBytes, a.q, 16); wr(r.motion, V, 12); wr(r.motion + 16, V, 12); k++;
    }
    static DWORD at_; if (!poseAsks_.empty() && now - at_ > 300) { at_ = now; poses_.clear(); for (size_t k = 0; k < poseAsks_.size();) { if (now - poseAsks_[k].second > 4000) { poseAsks_.erase(poseAsks_.begin() + k); continue; } const int i = byName(n, poseAsks_[k].first); BodyRef r; k++; if (i < 0) continue; const TagDef* T = tagOf(all[i].id); if (!T || !bodyAny(all[i], &r)) continue;
            LayPose p; p.name = all[i].name; const rg::Q q = { r.q[0], r.q[1], r.q[2], r.q[3] }; const rg::V m = rg::turn(q, { T->mid[0], T->mid[1], T->mid[2] }); for (int j = 0; j < 3; j++) p.at[j] = r.pos[j] - m[j]; for (int a = 0; a < 3; a++) { rg::V e = { a == 0 ? 1.0 : 0.0, a == 1 ? 1.0 : 0.0, a == 2 ? 1.0 : 0.0 }; e = rg::turn(q, e); for (int j = 0; j < 3; j++) p.R[3 * a + j] = e[j]; } poses_.push_back(p); } }
    ReleaseSRWLockExclusive(&layLock);
}
