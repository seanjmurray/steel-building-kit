// The Mod Loader reads its settings files in lines of 1023 characters at most: a longer value comes back cut. So a long list is kept in
// pieces: name, name_2, name_3 ... split at the commas. A list written the old way is the first piece.
#pragma once
#include <string>
#include <map>
#include <string.h>
#include "modloader.h"
static const int LONG_PIECE = 850, LONG_MOST = 24;
static std::string LongGet(const MLApi* ml, const char* mod, const char* name) {
    std::string all; static char b[16384];
    for (int k = 1; k <= LONG_MOST; k++) {
        const std::string key = k == 1 ? name : std::string(name) + "_" + std::to_string(k);
        b[0] = 0; ml->Setting(mod, key.c_str(), b, sizeof b);
        if (!b[0]) { if (k == 1) continue; break; }
        if (!all.empty()) all += ","; all += b;
    }
    return all;
}
static bool LongSet(const MLApi* ml, const char* mod, const char* name, const std::string& value) {
    size_t at = 0; char b[1200];
    if (value.size() > (size_t)LONG_PIECE * (LONG_MOST - 2)) return false;
    for (int k = 1; k <= LONG_MOST; k++) {
        size_t end = value.size();
        if (end - at > (size_t)LONG_PIECE) { end = value.rfind(',', at + LONG_PIECE); if (end == std::string::npos || end <= at) end = at + LONG_PIECE; }
        const std::string piece = at < value.size() ? value.substr(at, end - at) : "", key = k == 1 ? name : std::string(name) + "_" + std::to_string(k);
        at = end < value.size() && value[end] == ',' ? end + 1 : end;
        b[0] = 0; ml->Setting(mod, key.c_str(), b, sizeof b);
        if (k > 1 && piece.empty() && !b[0]) break;
        if (piece != b) ml->SetSetting(mod, key.c_str(), piece.c_str());
    }
    return true;
}
