// Sound. The Mod Loader has none, and pieces like ours may not have voices of their own, so this plays its own files, sounds\stl_*.wav, and puts them where
// they belong: quieter and duller with the distance, and from their side of the picture. SndMix works them out and knows nothing of Windows; the thread at the
// end hands the result to the sound card. Files that other mods bring are found under "pack/name"
struct SndDef { const char* name; float gain, reach; };        // reach: metres at which nothing is left of it
static const SndDef SNDS[] = { { "wrench", .75f, 60 }, { "done", .8f, 75 }, { "unbolt", .7f, 55 }, { "bite", .30f, 60 }, { "snap", .95f, 150 }, { "clang", .9f, 140 }, { "hook", .6f, 40 }, { "hum", .30f, 45 }, { "crack", .85f, 190 }, { "groan", .42f, 130 }, { "bolt", .26f, 150 }, { "beam", .7f, 170 }, { "sheet", .65f, 170 }, { "glass", .26f, 110 }, { "boom", 1.f, 320 }, { "rope", .35f, 30 }, { "horn", .8f, 230 }, { "beep", .5f, 45 }, { "chime", .55f, 60 },
    { "diesel", .65f, 110 }, { "steam", .75f, 170 }, { "crusher", .75f, 130 }, { "screen", .55f, 90 }, { "belt", .35f, 45 }, { "mill", .75f, 140 }, { "shop", .5f, 75 }, { "winder", .5f, 75 }, { "pump", .42f, 60 }, { "blades", .5f, 120 }, { "water", .6f, 75 }, { "pour", .75f, 85 }, { "hum", .25f, 16 }, { "flame", .5f, 75 }, { "corona", .5f, 55 }, { "wind", .07f, 1e9f } };      // wind: all round you, not from one place
static SndDef sndDef(const std::string& n) { if (n.size() == 5 && !n.compare(0, 4, "bird")) return { "", .22f, 95 }; for (auto& d : SNDS) if (n == d.name) return d; if (n.size() > 2 && isdigit((unsigned char)n.back()) && !isdigit((unsigned char)n[n.size() - 2])) { const std::string m = n.substr(0, n.size() - 1); for (auto& d : SNDS) if (m == d.name) return d; }      // crack2: one of several that take turns
     return { "", .6f, 80 }; }
struct SndClip { std::vector<short> s; int rate; int state; };  // state: 0 not read, 1 ready, 2 none
struct SndVoice { std::string clip, key; double at[3]; float gain, reach; double pos, step; int wait; bool loop, on; float l, r, a, z[2]; DWORD till; };      // l, r: how loud now; a, z: the dull filter; till: a loop that has to be asked for again
// a wall that sound has to get past: the middle of its foot, the way it runs, half its length, its height, what is left of a sound behind it, and how much duller that is
struct SndWall { double at[3], ux, uz, half, high; float left, dull; }; static std::vector<SndWall> sndWalls;
static SRWLOCK sndLock = SRWLOCK_INIT; static std::map<std::string, SndClip> sndClips; static std::vector<SndVoice> sndVoices; static double sndEar[3], sndDir[3] = { 0, 0, -1 }; static DWORD sndEarAt, sndTickAt; static float sndBusy;      // how loud the machines are here, just now
static bool sndTicked, sndNoSide, sndFront = true; static float sndVolume = .75f, sndMaster; static const int SND_RATE = 48000;
static bool sndOk(const char* n) { size_t k = 0; if (!n) return false; for (; n[k]; k++) if (k > 60 || !(isalnum((unsigned char)n[k]) || strchr("_-./ ", n[k]))) return false; return k && !strstr(n, "..") && n[0] != '/'; }
static void SndWake();
static void SndEar(const double* eye, const double* dir, DWORD now) { AcquireSRWLockExclusive(&sndLock); memcpy(sndEar, eye, sizeof sndEar); if (dir) memcpy(sndDir, dir, sizeof sndDir); sndNoSide = !dir; sndEarAt = now ? now : 1; ReleaseSRWLockExclusive(&sndLock); }
static double sndFar(const double* a) { return sqrt((a[0] - sndEar[0]) * (a[0] - sndEar[0]) + (a[1] - sndEar[1]) * (a[1] - sndEar[1]) + (a[2] - sndEar[2]) * (a[2] - sndEar[2])); }
static void sndPast(const double* a, float* left, float* dull) {      // under sndLock: from a to the ear
    for (auto& w : sndWalls) { const double nx = -w.uz, nz = w.ux, da = (a[0] - w.at[0]) * nx + (a[2] - w.at[2]) * nz, de = (sndEar[0] - w.at[0]) * nx + (sndEar[2] - w.at[2]) * nz; if ((da > 0) == (de > 0) || fabs(da - de) < 1e-6) continue; const double t = da / (da - de), x = a[0] + (sndEar[0] - a[0]) * t - w.at[0], z = a[2] + (sndEar[2] - a[2]) * t - w.at[2], y = a[1] + (sndEar[1] - a[1]) * t - w.at[1]; if (fabs(x * w.ux + z * w.uz) > w.half || y < -0.5 || y > w.high) continue; *left *= w.left; *dull *= w.dull; }
    *left = std::max(*left, .03f); *dull = std::max(*dull, .05f);
}
static void SndWalls(std::vector<SndWall>& w) { AcquireSRWLockExclusive(&sndLock); sndWalls.swap(w); ReleaseSRWLockExclusive(&sndLock); }
static void SndPlay(const char* name, const double* at, double gain = 1, int delay = 0) {      // once
    if (!sndOk(name) || !(gain > 0) || !std::isfinite(at[0] + at[1] + at[2])) return; const SndDef d = sndDef(name); AcquireSRWLockExclusive(&sndLock); int same = 0, ones = 0; const size_t kin = strlen(name); const bool take = kin > 2 && isdigit((unsigned char)name[kin - 1]) && strncmp(name, "bird", 4); for (auto& v : sndVoices) if (!v.loop) { ones++; if (v.clip == name) same++; else if (take && v.clip.size() == kin && !v.clip.compare(0, kin - 1, name, kin - 1)) same += v.pos < 4000 && !v.wait && !delay ? 3 : 1; } if (take && same > 3) { ReleaseSRWLockExclusive(&sndLock); return; }      // three beams that land at once are one landing: more of them is noise
    
    if (sndFront && sndVolume > 0 && same < 5 && ones < 24 && sndFar(at) < d.reach) { static unsigned turn = 7; turn = turn * 1103515245u + 12345u; SndVoice v = {}; v.clip = name; memcpy(v.at, at, sizeof v.at); v.gain = d.gain * (float)std::min(2.0, gain); v.reach = d.reach; v.step = !strcmp(name, "horn") || !strcmp(name, "beep") || !strcmp(name, "chime") ? 1 : .95 + .1 * ((turn >> 16) % 100) / 99; v.wait = std::max(0, std::min(10000, delay + (d.reach > 145 ? (int)(sndFar(at) / .343) : 0))) * (SND_RATE / 1000);      // sound needs its time: a wall that comes down 100 m off is heard when it lies
         v.on = true; v.a = 1; sndClips[name]; sndVoices.push_back(v); }
    ReleaseSRWLockExclusive(&sndLock); SndWake();
}
struct SndLoop { std::string key, clip; double at[3]; float gain; };
static void sndKeep(const SndLoop& q, DWORD till) {             // under sndLock
    for (auto& v : sndVoices) if (v.loop && v.key == q.key && v.clip == q.clip) { memcpy(v.at, q.at, sizeof v.at); v.gain = sndDef(q.clip).gain * q.gain; v.till = till; v.on = true; return; }
    if (sndVoices.size() > 600) return; const SndDef d = sndDef(q.clip); SndVoice v = {}; v.loop = v.on = true; v.key = q.key; v.clip = q.clip; memcpy(v.at, q.at, sizeof v.at); v.gain = d.gain * q.gain; v.reach = d.reach; v.till = till; v.a = 1; unsigned h = 2166136261u; for (char c : q.key) h = (h ^ (unsigned char)c) * 16777619u; v.pos = -1 - (h % 997) / 997.0; v.step = .97 + .06 * ((h >> 12) % 100) / 99; sndClips[q.clip]; sndVoices.push_back(v);      // two of a kind start apart and run a little apart
}
static void SndLoops(const std::vector<SndLoop>& L) {           // all that runs, once a second: what is not in it any more fades
    AcquireSRWLockExclusive(&sndLock); for (auto& v : sndVoices) if (v.loop && !v.till) v.on = false; for (auto& q : L) if (sndOk(q.clip.c_str())) sndKeep(q, 0); ReleaseSRWLockExclusive(&sndLock); SndWake();
}
static void SndHold(const char* key, const char* name, const double* at, double gain, DWORD now) { if (!sndOk(name) || !(gain > 0) || !std::isfinite(at[0] + at[1] + at[2])) return; SndLoop q; q.key = std::string("~") + key; q.clip = name; memcpy(q.at, at, sizeof q.at); q.gain = (float)std::min(2.0, gain); AcquireSRWLockExclusive(&sndLock); const DWORD t = now + 700; sndKeep(q, t ? t : 1); ReleaseSRWLockExclusive(&sndLock); SndWake(); }      // as long as it is asked for
// one of several takes of a sound, never the same twice in a row
static std::string sndTake(const char* name) {
    static const struct { const char* n; int of; } TAKES[] = { { "crack", 3 }, { "groan", 3 }, { "bolt", 3 }, { "beam", 3 }, { "sheet", 2 }, { "boom", 2 } }; static int last[6]; static unsigned t = 3;
    for (int k = 0; k < 6; k++) if (!strcmp(name, TAKES[k].n)) { t = t * 1103515245u + 12345u; int q = (int)((t >> 16) % (TAKES[k].of - 1)); if (q >= last[k]) q++; last[k] = q; return std::string(name) + (char)('1' + q); } return name;
}
// IMA ADPCM, one channel: four bits a sample, a quarter of the size
static bool sndIma(const char* d, size_t n, int block, size_t want, std::vector<short>* out) {
    static const short STEP[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 }; static const signed char MOVE[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
    if (block < 36 || block > 8192) return false; for (size_t a = 0; a + 4 <= n; a += block) {
        const size_t e = std::min(n, a + block); int v = (short)((unsigned char)d[a] | (unsigned char)d[a + 1] << 8), i = (unsigned char)d[a + 2]; if (i > 88) return false; out->push_back((short)v);
        for (size_t k = a + 4; k < e; k++) for (int h = 0; h < 2; h++) { const int q = h ? (unsigned char)d[k] >> 4 : d[k] & 15, s = STEP[i]; int m = s >> 3; if (q & 1) m += s >> 2; if (q & 2) m += s >> 1; if (q & 4) m += s; v = std::max(-32768, std::min(32767, q & 8 ? v - m : v + m)); i = std::max(0, std::min(88, i + MOVE[q & 7])); out->push_back((short)v); } }
    if (want > 32 && want < out->size()) out->resize(want); return out->size() > 32;      // the last block is filled up: what is too much would be a gap where a loop goes round
}
// 16 bit PCM, one channel or two (made one), or IMA ADPCM, any rate
static bool SndWav(const std::string& f, SndClip* c) {
    auto u4 = [&](size_t i) { unsigned v; memcpy(&v, &f[i], 4); return v; }; auto u2 = [&](size_t i) { unsigned short v; memcpy(&v, &f[i], 2); return v; };
    if (f.size() < 44 || f.compare(0, 4, "RIFF") || f.compare(8, 4, "WAVE")) return false; int ch = 0, ima = 0; size_t fact = 0; c->rate = 0; for (size_t i = 12; i + 8 <= f.size();) { const size_t n = u4(i + 4), a = i + 8; if (!f.compare(i, 4, "fmt ")) { if (n < 16 || a + 16 > f.size()) return false; ch = u2(a + 2); c->rate = (int)u4(a + 4); if (u2(a) == 0x11 && u2(a + 14) == 4 && ch == 1) ima = u2(a + 12); else if ((u2(a) != 1 && u2(a) != 0xFFFE) || u2(a + 14) != 16) return false; }
        else if (!f.compare(i, 4, "fact") && n >= 4 && a + 4 <= f.size()) fact = u4(a);
        else if (!f.compare(i, 4, "data")) { if ((ch != 1 && ch != 2) || c->rate < 4000 || c->rate > 192000) return false; if (ima) return sndIma(&f[a], std::min(n, f.size() - a), ima, fact, &c->s); const size_t m = std::min(n, f.size() - a) / (2 * ch); c->s.resize(m); for (size_t k = 0; k < m; k++) { int v = (short)u2(a + 2 * ch * k); if (ch == 2) v = (v + (short)u2(a + 2 * ch * k + 2)) / 2; c->s[k] = (short)v; } return m > 32; }
        i = a + n + (n & 1); if (n > f.size()) return false; } return false;
}
// the next piece of sound, two channels. now: the clock; front: the game is the window in front
static bool SndMix(short* out, int frames, DWORD now, bool front) {
    static std::vector<float> L, R; L.assign(frames, 0); R.assign(frames, 0); AcquireSRWLockExclusive(&sndLock); bool any = false; sndFront = front;      // while you are elsewhere nothing piles up to be heard at once when you return
    const bool runs = front && sndTicked && now - sndTickAt < 450; const float want = runs ? sndVolume * sndVolume : 0; const double rx = -sndDir[2], rz = sndDir[0], rl = std::max(1e-6, hypot(rx, rz));
    int air_ = -1; float busy_ = 0; struct Heard { float g; size_t i; }; std::vector<Heard> H; std::vector<float> gl(sndVoices.size(), 0), gr(sndVoices.size(), 0), al(sndVoices.size(), 1);
    for (size_t i = 0; i < sndVoices.size(); i++) { SndVoice& v = sndVoices[i]; if (v.till && (int)(v.till - now) < 0) v.on = false; if (!v.on) continue; const double d = sndFar(v.at); if (d >= v.reach) continue; if (v.reach > 1e8f) { gl[i] = gr[i] = v.gain; air_ = (int)i; continue; }
        const double fall = 1 - d / v.reach * (d / v.reach), g = v.gain * 7 / (7 + .8 * std::max(0.0, d - 7)) * fall * fall, side = sndNoSide || d < .01 ? 0 : ((v.at[0] - sndEar[0]) * rx + (v.at[2] - sndEar[2]) * rz) / rl / std::max(d, 2.5) * .8;
        gl[i] = (float)(g * sqrt((1 - side) / 1.0) ); gr[i] = (float)(g * sqrt((1 + side) / 1.0)); const double cut = 16000 / (1 + pow(d / 28, 1.4)); al[i] = (float)(1 - exp(-2 * 3.14159265 * cut / SND_RATE)); H.push_back({ (float)g, i }); }
    std::sort(H.begin(), H.end(), [](const Heard& a, const Heard& b) { return a.g > b.g; }); std::map<std::string, int> kinds; int loops = 0; for (auto& h : H) { const SndVoice& v = sndVoices[h.i]; if (v.loop && (++kinds[v.clip] > 3 || ++loops > 14)) gl[h.i] = gr[h.i] = 0; else if (!sndWalls.empty()) { float left = 1, dull = 1; sndPast(v.at, &left, &dull); gl[h.i] *= left; gr[h.i] *= left; al[h.i] = 1 - powf(1 - al[h.i], dull); if (v.loop) busy_ += gl[h.i]; } else if (v.loop) busy_ += gl[h.i]; }
    // room for the big ones: while a cut or a landing begins, everything else steps back, and comes up again behind it
    { static float duck = 1; bool big = false; for (auto& v : sndVoices) if (!v.loop && v.on && !v.wait && (!v.clip.compare(0, 5, "crack") || !v.clip.compare(0, 4, "boom")) && v.pos < 9000 && sndFar(v.at) < 90) big = true; duck += ((big ? .22f : 1.f) - duck) * (big ? .8f : .045f); if (duck < .98f) for (size_t i = 0; i < sndVoices.size(); i++) if (sndVoices[i].clip.compare(0, 5, "crack") && sndVoices[i].clip.compare(0, 4, "boom")) gl[i] *= duck, gr[i] *= duck; }
    sndBusy = busy_; if (air_ >= 0) gl[air_] = gr[air_] = gl[air_] / (1 + 7 * busy_);      // by a running crusher nobody hears the birds
    // forty conveyors: the three nearest are enough
    for (size_t i = 0; i < sndVoices.size(); i++) {
        SndVoice& v = sndVoices[i]; auto it = sndClips.find(v.clip); if (it == sndClips.end() || it->second.state == 2) { v.on = false; v.loop = false; v.wait = 0; v.pos = 1e12; continue; } if (!it->second.state) { any = true; continue; }
        const SndClip& c = it->second; const double len = (double)c.s.size(), step = v.step * c.rate / SND_RATE; if (v.loop && v.pos < 0) v.pos = (-1 - v.pos) * len; if (v.loop && gl[i] + gr[i] < 1e-5f && v.l + v.r < 1e-5f) { v.l = v.r = 0; continue; } any = true;
        int k = 0; if (!v.loop) { if (!v.pos && !v.wait) v.l = gl[i], v.r = gr[i]; if (v.wait >= frames) { v.wait -= frames; continue; } k = v.wait; if (v.wait) v.l = gl[i], v.r = gr[i]; v.wait = 0; }
        const float ease = v.loop ? .12f : .3f, l1 = v.l + (gl[i] - v.l) * ease, r1 = v.r + (gr[i] - v.r) * ease, dl = (l1 - v.l) / frames, dr = (r1 - v.r) / frames; v.a += (al[i] - v.a) * .3f; float gL = v.l, gR = v.r;
        for (; k < frames; k++) { if (v.pos >= len) { if (!v.loop) break; v.pos -= len * floor(v.pos / len); } const size_t p = (size_t)v.pos; const float f = (float)(v.pos - p), s0 = c.s[p], s1 = p + 1 < c.s.size() ? c.s[p + 1] : v.loop ? c.s[0] : 0; const float x = (s0 + (s1 - s0) * f) / 32768; v.z[0] += (x - v.z[0]) * v.a; v.z[1] += (v.z[0] - v.z[1]) * std::min(1.f, v.a * 2.5f); L[k] += v.z[1] * gL; R[k] += v.z[1] * gR; gL += dl; gR += dr; v.pos += step; }
        v.l = l1; v.r = r1;
    }
    sndVoices.erase(std::remove_if(sndVoices.begin(), sndVoices.end(), [&](const SndVoice& v) { if (v.loop) return !v.on && v.l + v.r < 1e-4f; auto c = sndClips.find(v.clip); return c == sndClips.end() || c->second.state == 2 || (c->second.state == 1 && v.pos >= c->second.s.size()); }), sndVoices.end());
    const float m0 = sndMaster, m1 = sndMaster + (want - sndMaster) * .25f; sndMaster = m1 < 1e-5f ? 0 : m1; ReleaseSRWLockExclusive(&sndLock);
    static float hold_ = 1; float top = 0; for (int k = 0; k < frames; k++) top = std::max(top, std::max(fabsf(L[k]), fabsf(R[k])) * std::max(m0, m1)); const float h0 = hold_, h1 = top * hold_ > .9f ? .9f / top : std::min(1.f, hold_ + .02f); hold_ = h1;      // too much at once is turned down as a whole. Squashing the peaks is what makes it sound cheap
    for (int k = 0; k < frames; k++) { const float m = m0 + (m1 - m0) * k / frames, h = h1 < h0 ? h1 : h0 + (h1 - h0) * k / frames; for (int e = 0; e < 2; e++) { const float x = (e ? R : L)[k] * m * h; out[2 * k + e] = (short)(32000 * (fabsf(x) < .9f ? x : (x > 0 ? 1 : -1) * (.9f + .1f * tanhf((fabsf(x) - .9f) * 10)))); } }
    return any && (m1 > 1e-5f || want > 0);
}
static std::string SndNext() { AcquireSRWLockShared(&sndLock); std::string n; for (auto& c : sndClips) if (!c.second.state) { n = c.first; break; } ReleaseSRWLockShared(&sndLock); return n; }
static void SndGive(const std::string& n, const std::string& file) { SndClip c; c.rate = 0; c.state = SndWav(file, &c) ? 1 : 2; AcquireSRWLockExclusive(&sndLock); sndClips[n] = std::move(c); ReleaseSRWLockExclusive(&sndLock); }
static void SndTick(DWORD now, float volume) { AcquireSRWLockExclusive(&sndLock); sndTickAt = now; sndTicked = true; sndVolume = std::max(0.f, std::min(1.f, volume)); if (sndVolume <= 0) sndVoices.clear(); ReleaseSRWLockExclusive(&sndLock); }
static void SndForget() { AcquireSRWLockExclusive(&sndLock); sndVoices.clear(); ReleaseSRWLockExclusive(&sndLock); }
#ifndef STL_NO_FILES
#include <mmsystem.h>
static HANDLE sndEvent;
static void SndWake() { if (sndEvent) SetEvent(sndEvent); }
static std::wstring SndPath(const std::string& n) {             // "horn": ours. "pack/horn": a file of that mod, in its sounds folder
    const size_t c = n.find('/'); const std::string pack = c == std::string::npos ? MOD : n.substr(0, c), file = c == std::string::npos ? "stl_" + n : n.substr(c + 1); const std::wstring d = PackDir(pack); if (d.empty()) return L""; std::wstring w = d + L"\\sounds\\"; for (char q : file) w += q == '/' ? L'\\' : (wchar_t)(unsigned char)q; return w + L".wav";
}
static DWORD WINAPI SndThread(LPVOID) {
    wchar_t p[MAX_PATH]; const UINT k = GetSystemDirectoryW(p, MAX_PATH - 16); if (!k || k > MAX_PATH - 16) return 0; wcscat(p, L"\\winmm.dll"); HMODULE w = LoadLibraryW(p); if (!w) { ml->Log(MOD, "sound: Windows gives no winmm.dll"); return 0; }
#define SND_FN(f) auto f##_ = (decltype(&f))(void*)GetProcAddress(w, #f)
    SND_FN(waveOutOpen); SND_FN(waveOutPrepareHeader); SND_FN(waveOutUnprepareHeader); SND_FN(waveOutWrite); SND_FN(waveOutReset); SND_FN(waveOutClose);
    if (!waveOutOpen_ || !waveOutPrepareHeader_ || !waveOutUnprepareHeader_ || !waveOutWrite_ || !waveOutReset_ || !waveOutClose_) return 0;
    const int N = 4, F = 960; static short buf[N][2 * F]; WAVEHDR h[N]; memset(h, 0, sizeof h); HWAVEOUT o = NULL; HANDLE done = CreateEventW(NULL, FALSE, FALSE, NULL); DWORD quiet = 0; bool said = false, bad = false; const DWORD me = GetCurrentProcessId();
    auto shut = [&]() { if (!o) return; waveOutReset_(o); for (auto& q : h) waveOutUnprepareHeader_(o, &q, sizeof q); waveOutClose_(o); o = NULL; };
    for (;;) {
        for (std::string n; !(n = SndNext()).empty();) { std::string s; const std::wstring f = SndPath(n); FILE* t = f.empty() ? NULL : _wfopen(f.c_str(), L"rb"); if (t) { fseek(t, 0, SEEK_END); const long z = ftell(t); fseek(t, 0, SEEK_SET); if (z > 0 && z < 24 << 20) { s.resize(z); s.resize(fread(&s[0], 1, z, t)); } fclose(t); } SndGive(n, s); AcquireSRWLockShared(&sndLock); const bool ok = sndClips[n].state == 1; ReleaseSRWLockShared(&sndLock); if (!ok) ml->Log(MOD, "sound %s: %s", n.c_str(), s.empty() ? "no such file" : "not a 16 bit PCM .wav"); }
        if (!o) {
            static short probe[2 * F]; DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); if (!SndMix(probe, 0, GetTickCount(), pid == me)) { WaitForSingleObject(sndEvent, 250); continue; }
            WAVEFORMATEX x; memset(&x, 0, sizeof x); x.wFormatTag = WAVE_FORMAT_PCM; x.nChannels = 2; x.nSamplesPerSec = SND_RATE; x.wBitsPerSample = 16; x.nBlockAlign = 4; x.nAvgBytesPerSec = SND_RATE * 4;
            if (waveOutOpen_(&o, WAVE_MAPPER, &x, (DWORD_PTR)done, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { o = NULL; if (!bad) { bad = true; ml->Log(MOD, "sound: no sound device yet, trying again now and then"); } Sleep(3000); continue; }
            memset(h, 0, sizeof h); for (int i = 0; i < N; i++) { h[i].lpData = (LPSTR)buf[i]; h[i].dwBufferLength = sizeof buf[i]; waveOutPrepareHeader_(o, &h[i], sizeof h[i]); h[i].dwFlags |= WHDR_DONE; } quiet = 0; if (!said) { said = true; ml->Log(MOD, "sound: on"); }
        }
        DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); bool any = false, wrote = false, fail = false;
        for (auto& q : h) if (q.dwFlags & WHDR_DONE) { const bool a = SndMix((short*)q.lpData, F, GetTickCount(), pid == me); any |= a; wrote = true; q.dwFlags &= ~WHDR_DONE; if (waveOutWrite_(o, &q, sizeof q) != MMSYSERR_NOERROR) { fail = true; break; } }
        if (fail) { shut(); Sleep(1500); continue; } if (wrote) { if (any) quiet = 0; else if (++quiet > 150) { shut(); continue; } }      // some seconds of nothing: the card is let go
        WaitForSingleObject(done, 100);
    }
}
static void SndStart() {                                       // at the first tick, never while the DLL is being loaded
    static bool is; if (is) return; is = true; HMODULE m; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCWSTR)(void*)&SndThread, &m);      // the thread runs in here for good
    sndEvent = CreateEventW(NULL, FALSE, FALSE, NULL); HANDLE t = CreateThread(NULL, 0, &SndThread, NULL, 0, NULL); if (t) { SetThreadPriority(t, THREAD_PRIORITY_HIGHEST); CloseHandle(t); }
}
#else
static void SndWake() {}
static void SndStart() {}
#endif
