// what this part of the mod costs, for the log: one line a minute. Draw calls come by the thousand, so one in 64 is timed and the rest are counted
#pragma once
static const char* meterDoing = "";                              // what a tick was busy with, for the worst one
struct Meter_ { double sum, worst; unsigned n; };
static Meter_ meterTick, meterDraw; static volatile unsigned meterItems; static DWORD meterAt; static double meterSite; static int meterPieces;      // meterSite: ms of the first tick on a site
static double msNow() { static LARGE_INTEGER f; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER t; QueryPerformanceCounter(&t); return f.QuadPart ? t.QuadPart * 1000.0 / f.QuadPart : 0; }
template<class F> static void MeterTick(uintptr_t site, const char* what, F tick) {
    static uintptr_t was; const bool first = site != was; was = site; static const char* worst_ = ""; static unsigned slow; meterDoing = ""; const double a = msNow(); tick(site); const double d = msNow() - a; const DWORD now = GetTickCount();
    if (first) { meterTick = Meter_(); meterDraw = Meter_(); meterItems = 0; meterAt = now; meterSite = d; return; }
    meterTick.sum += d; meterTick.n++; if (d > meterTick.worst) meterTick.worst = d, worst_ = meterDoing; slow += d > 4;
    if (now - meterAt < 60000) return;
    const unsigned items = meterItems; const double each = meterDraw.n ? meterDraw.sum / meterDraw.n : 0;
    ml->Log(MOD, "time: %s %.2f ms a tick on average, %.1f at worst%s%s, %u over 4 ms; %.0f things drawn a tick, %.2f ms for them; %d pieces", what, meterTick.sum / meterTick.n, meterTick.worst, *worst_ ? " " : "", worst_, slow, (double)items / meterTick.n, each * items / meterTick.n, meterPieces);
    if (meterSite > 0) { ml->Log(MOD, "time: the first tick on this site took %.1f ms", meterSite); meterSite = 0; }
    meterTick = Meter_(); meterDraw = Meter_(); meterItems = 0; meterAt = now; slow = 0; worst_ = "";
}
template<class F> static void MeterDraw(F draw) { const unsigned k = meterItems; meterItems = k + 1; if (k & 63) { draw(); return; } const double a = msNow(); draw(); const double d = msNow() - a; meterDraw.sum += d; meterDraw.n++; if (d > meterDraw.worst) meterDraw.worst = d; }
