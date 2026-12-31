#pragma once
// CZ Site Build holds what is bolted by making its body one that nothing moves. Such a one is not asleep and not awake: told that it is ours, CZ lets go of it, and it wakes
static bool czHolds(const BodyRef& r) { uint8_t k = 9; return finder.posBytes == 32 && rd(r.at + 0x88, &k, 1) && k == 1; }
static bool awake_(const BodyRef& r) { return r.m.active != 0xFFFFFFFFu && !czHolds(r); }
static std::set<std::string> quiet_;      // not told to be ours in this tick
static std::unordered_map<std::string, int> rouse_;
// a body that is to fall has to be awake, and only CZ and the game can wake it. One that CZ holds: say it is ours. One that lies asleep: say nothing for a few ticks, have it set down where it is, and say it then.
// A put for a piece that is ours is thrown away, and saying it again to a sleeper does nothing (1.2.30: the corner hung in the air for eleven seconds)
static bool rouse(uintptr_t site, const SBPlaced& p, const BodyRef* r) {
    if (r && awake_(*r)) { SB_Mine(site, p.machine); if (!rouse_.empty()) rouse_.erase(p.name); return true; } const int t = rouse_[p.name]++; if (t < 4) { SB_Mine(site, p.machine); return false; }
    const int k = (t - 4) % 18; if (k > 9) { SB_Mine(site, p.machine); return false; } quiet_.insert(p.name); if (k == 4) { const double a[3] = { p.at[0], p.at[1] + 0.01, p.at[2] }; SB_Put(site, p.machine, a, p.yaw); } return false;
}
