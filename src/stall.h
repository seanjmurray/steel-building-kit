// Freezes, for the log: an image that took longer than a quarter of a second, with what the game was at, how busy the computer was and the weather. Costs two readings of the clock an image
#pragma once
#ifndef __MINGW32__      // the physics benches build this file on Linux: nothing to measure there
namespace stall { static void Tick(double, double) {} static void Frame(uintptr_t, int) {} }
#else
namespace stall {
struct Mem { DWORD cb, faults; SIZE_T peakWs, ws, a, b, c, d, page, peakPage; };
static double frameAt, tickEnd, away, ownMs; static DWORD ticks; static double cpuWas, thrWas, thrAway; static DWORD faultsWas, toldRain; static unsigned said, dropped; static float rainWas = -1; static double lostMs, worstMs; static unsigned count; static DWORD minuteAt; static uintptr_t of;
static uint32_t rainAt, wetAt, tempAt; static bool looked;
static double secs(const FILETIME& f) { return ((ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime) / 1e4; }      // ms
static double cpu() { FILETIME a, b, k, u; return GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u) ? secs(k) + secs(u) : 0; }
static double thr() { FILETIME a, b, k, u; return GetThreadTimes(GetCurrentThread(), &a, &b, &k, &u) ? secs(k) + secs(u) : 0; }
static bool mem(Mem* m) { typedef BOOL(WINAPI * F)(HANDLE, Mem*, DWORD); static F f = (F)(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "K32GetProcessMemoryInfo"); m->cb = sizeof *m; return f && f(GetCurrentProcess(), m, sizeof *m); }
// the game's own log line "weather: tick ..." reads rain, wetness and temperature off the site just before it: where they are in this build
static void Look(const uint8_t* g) {
    looked = true; if (!g || g[0] != 'M' || g[1] != 'Z') return; const IMAGE_NT_HEADERS64* nt = (const IMAGE_NT_HEADERS64*)(g + *(const int32_t*)(g + 0x3C)); const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt); uint32_t tl = 0, th = 0, str = 0;
    static const char want[] = "weather: tick %d, %s, temperature"; const size_t wn = sizeof want - 1;
    for (int k = 0; k < nt->FileHeader.NumberOfSections; k++) { const uint32_t lo = s[k].VirtualAddress, hi = lo + (s[k].SizeOfRawData ? s[k].Misc.VirtualSize : 0); if (!strncmp((const char*)s[k].Name, ".text", 5)) tl = lo, th = hi; else if (!strncmp((const char*)s[k].Name, ".rdata", 6)) for (uint32_t i = lo; i + wn < hi && !str; i++) if (g[i] == 'w' && !memcmp(g + i, want, wn)) str = i; }
    for (uint32_t i = tl; str && i + 7 < th; i++) {
        if ((g[i] != 0x48 && g[i] != 0x4C) || g[i + 1] != 0x8D || (g[i + 2] & 0xC7) != 5) continue; int32_t d; memcpy(&d, g + i + 3, 4); if (i + 7 + d != str) continue;
        for (uint32_t j = i > tl + 0xA0 ? i - 0xA0 : tl; j + 8 < i; j++) { uint32_t v; memcpy(&v, g + j + 4, 4); if (g[j] != 0xC5 || v < 0x100 || v >= 0x40000) continue; if (g[j + 1] == 0xFA && g[j + 2] == 0x10 && g[j + 3] == 0x83) rainAt = v; else if (g[j + 1] == 0xFA && g[j + 2] == 0x10 && g[j + 3] == 0x93) tempAt = v; else if (g[j + 2] == 0x5A && g[j + 3] == 0x9B) wetAt = v; }
        break;
    }
}
static float at(uintptr_t site, uint32_t off) { float v = 0; SIZE_T n = 0; return off && ReadProcessMemory(GetCurrentProcess(), (const void*)(site + off), &v, 4, &n) && n == 4 && std::isfinite(v) ? v : -1; }
static void Tick(double a, double b) { const double c = thr(); if (tickEnd > 0 && a - tickEnd > away) away = a - tickEnd, thrAway = c - thrWas; if (b - a > ownMs) ownMs = b - a; tickEnd = b; thrWas = c; ticks++; }
static void Frame(uintptr_t site, int loose) {
    if (!site) { frameAt = 0; return; } if (!looked) { Look(ml->game); ml->Log(MOD, rainAt && wetAt ? "freezes: the weather is read at site+0x%X" : "freezes: the weather was not found in this build", rainAt); }
    const double t = msNow(), c = cpu(); const DWORD now = GetTickCount(); if (site != of || frameAt <= 0) { of = site; frameAt = t; cpuWas = c; away = ownMs = 0; ticks = 0; rainWas = -1; minuteAt = now; lostMs = worstMs = 0; count = 0; Mem m; if (mem(&m)) faultsWas = m.faults; return; }
    const double d = t - frameAt; const float rain = at(site, rainAt), wet = at(site, wetAt), temp = at(site, tempAt);
    if (rainAt && (rainWas < 0 || (rain > .05f) != (rainWas > .05f) || (fabsf(rain - rainWas) > 2 && now - toldRain > 20000))) { ml->Log(MOD, "weather: rain %.1f mm an hour%s, wetness %.2f, %.0f C", rain, rainWas < 0 ? " at the start" : rain <= .05f ? ": it stopped" : rainWas <= .05f ? ": it began" : "", wet, temp); rainWas = rain; toldRain = now; }
    if (d > 250) {
        count++; lostMs += d; if (d > worstMs) worstMs = d; Mem m = {}; const bool ok = mem(&m); MEMORYSTATUSEX all_ = {}; all_.dwLength = sizeof all_; GlobalMemoryStatusEx(&all_); DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        if (said < 150) said++, ml->Log(MOD, "freeze: %.2f s. Longest stretch away from this mod %.2f s (its thread worked %.2f s of it), this mod %.1f ms, %u ticks; the game used %.1f cores; rain %.1f, wetness %.2f; %d loose pieces; %u page faults, game %.1f GB, free %.1f of %.0f GB; window %s", d / 1000, away / 1000, thrAway / 1000, ownMs, (unsigned)ticks, (c - cpuWas) / d, rain, wet, loose, ok ? (unsigned)(m.faults - faultsWas) : 0u, m.ws / 1073741824., all_.ullAvailPhys / 1073741824., all_.ullTotalPhys / 1073741824., pid == GetCurrentProcessId() ? "in front" : "behind another");
        else dropped++;
        faultsWas = m.faults;
    } else { static unsigned k; if ((++k & 15) == 0) { Mem m; if (mem(&m)) faultsWas = m.faults; } }
    if (now - minuteAt >= 60000) { if (count) ml->Log(MOD, "freezes: %u in this minute, %.1f s in all, %.1f s the longest; rain %.1f mm an hour, wetness %.2f%s", count, lostMs / 1000, worstMs / 1000, rain, wet, dropped ? "; no more single lines" : ""); count = 0; lostMs = worstMs = 0; minuteAt = now; }
    frameAt = msNow(); cpuWas = c; away = ownMs = 0; ticks = 0;
}
}
#endif
