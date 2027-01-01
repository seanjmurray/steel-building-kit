// The kit without CZ Site Build: nothing of it can be seen from here, so it can do nothing, and used to say nothing either (1 Jan: a guest whose mods folder had lost CZ's mods)
#pragma once
static const char* const NO_CZ = "Steel Building Kit: CZ Site Build is missing or did not start. Without it nothing can be bolted or cut";
struct NoCz { uintptr_t site = 0; DWORD at = 0, last = 0; int told = 0; bool logged = false;
    bool Say(uintptr_t s, bool there, DWORD now) {             // true: show it now. Ten seconds after a site opens, then twice more, a minute apart
        if (s != site) { site = s; at = now; told = 0; } if (there || told >= 3 || now - (told ? last : at) < (told ? 60000u : 10000u)) return false; told++; last = now; return true; } };
static bool czThere() { return GetModuleHandleW(L"site_build.dll") || GetModuleHandleW(L"site_build.1.dll"); }
