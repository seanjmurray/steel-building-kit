// The game's sound step goes through everything on the site in every image, and for each thing it searches its lists of cranes, trucks, trains... from the start: with 640
// pieces that is 6 to 8 ms an image, though a beam at rest makes no sound at all. Here our own pieces that have no sound of their own and have not moved for a while are left
// out of that one call: their places in the list are empty while it runs (the game passes over empty places) and are filled again right after it. Each of them is let in every
// 32nd image, so what the game keeps for it stays up to date, and at once again after it moved. Only for the game build whose places are known.
#pragma once
struct Hush {
    static const uint32_t SITE = 0xBB4355, STEP = 0xBA2C50;    // where the sound step calls "everything on the site", and that function (sound, site, ear, seconds, out)
    static const size_t LIST = 0x15760, COUNT = 0x15768, REC = 0x1B78, RECS = 0x1B80, ONE = 0x1B60; enum { EACH = 16, REST = 3, POSE = 0xF0 };
    typedef void (*Step)(char*, char*, void*, float, void*);
    typedef void* (*PoseFn)(void*, void*);
    struct Seen { void* o; bool ours; int still; double at[3]; float turn[4]; };
    Step was = 0; bool on = true, ready = false; unsigned image = 0; std::vector<Seen> seen; std::vector<std::pair<void**, void*>> out; void** list = 0; size_t left = 0, ours = 0, images = 0; double ms = 0; long long hz = 1; DWORD told = 0; int look = 0; char seenAs[3][120] = {};
    static Hush& it() { static Hush h; return h; }
    // ours, by its name on the site ("delivered_stl_m_col_4"): beams, walls, plates. The shear is a tool of the excavator, and is left alone. In 1.2.29 this asked the sound's own
    // record for an item's name, and in the game that name never was one of ours
    static bool silent(void* o) { const char* t = *(const char* const*)((char*)o + 8); const size_t n = *(const size_t*)((char*)o + 16); return t && n > 14 && n < 96 && !memcmp(t, "delivered_stl_", 14) && memcmp(t + 14, "shear", 5); }
    void back() { for (auto& q : out) if (!*q.first) *q.first = q.second; out.clear(); }
    void run(char* snd, char* site, void* ear, float dt, void* to) {
        LARGE_INTEGER a, b; QueryPerformanceCounter(&a); image++; back(); left = 0;
        void** L = *(void***)(site + LIST); const size_t n = *(size_t*)(site + COUNT), m = *(size_t*)(snd + RECS); char* R = *(char**)(snd + REC);
        if (on && L && R && n && n <= 65536 && m >= n) {
            if (seen.size() != n) { Seen none; memset(&none, 0, sizeof none); seen.resize(n, none); }
            for (size_t i = 0; i < n; i++) {
                Seen& s = seen[i]; void* o = L[i]; if (!o) { s.o = 0; s.ours = false; continue; } if (s.o != o) { s.o = o; s.ours = false; s.still = 0; memset(s.at, 0, sizeof s.at); memset(s.turn, 0, sizeof s.turn); }
                if ((i + image) % EACH == 0) {
                    s.ours = silent(o); if (s.ours && look < 3) { const char* r = R + i * ONE; snprintf(seenAs[look++], sizeof seenAs[0], "%.40s: %s, item %d, sound of its own %s", *(const char* const*)((char*)o + 8), *(void* const*)r == o ? "its record" : "another record", r[0x38], *(void* const*)(r + 0x40) ? "yes" : "no"); }
                    if (s.ours) {
                        alignas(64) char p[512]; memset(p, 0, sizeof p); ((PoseFn)(*(void***)o)[POSE / 8])(p, o); double at[3]; float turn[4]; memcpy(at, p, sizeof at); memcpy(turn, p + 32, sizeof turn); double e = 0; for (int c = 0; c < 3; c++) e = std::max(e, fabs(at[c] - s.at[c]));
                        for (int c = 0; c < 4; c++) e = std::max(e, (double)fabs(turn[c] - s.turn[c])); memcpy(s.at, at, sizeof at); memcpy(s.turn, turn, sizeof turn); s.still = e < 0.002 ? std::min(s.still + 1, 99) : 0;
                    }
                }
                if (s.ours && s.still >= REST && (i + image) % (2 * EACH)) { out.push_back({ L + i, o }); L[i] = 0; }
            }
            left = out.size();
        }
        was(snd, site, ear, dt, to); back();
        QueryPerformanceCounter(&b); ms += (b.QuadPart - a.QuadPart) * 1000.0 / hz; ours += left; images++;
    }
    static void step(char* snd, char* site, void* ear, float dt, void* to) { it().run(snd, site, ear, dt, to); }
    void Start(const MLApi* ml, const char* mod) {
        LARGE_INTEGER f; QueryPerformanceFrequency(&f); hz = f.QuadPart ? f.QuadPart : 1; told = GetTickCount();
        if (ml->version < 5 || !ml->HookCall || strcmp(ml->game_id, "8bc760ee0dcf")) { ml->Log(mod, "sound step: this game build is not known, left as it is"); return; }
        ready = ml->HookCall(mod, SITE, STEP, (void*)&step, (void**)&was) != 0; ml->Log(mod, ready ? "sound step: ready" : "sound step: the call was not found, left as it is");
    }
    void Tell(const MLApi* ml, const char* mod, DWORD now) {   // once a minute, with the mean of that minute
        if (!ready || now - told < 60000) return; told = now; if (images) ml->Log(mod, "sound step: %.2f ms an image, %.0f of our silent pieces at rest left out%s", ms / images, (double)ours / images, on ? "" : " (off)"); for (int i = 0; i < look; i++) if (seenAs[i][0]) ml->Log(mod, "sound step: %s", seenAs[i]), seenAs[i][0] = 0; ms = 0; ours = images = 0;
    }
};
