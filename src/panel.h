// The window that sets a board, a scale or a beacon. The window (panel.cpp) only draws and changes the text it was given; the rest is in boards.h
#pragma once
#include <map>
#include <string>
#include <vector>
#include "modloader.h"
// the menu: what its pages show, and what was clicked
struct MenuKey { std::string group, what, chip, clash; bool usual, must; }; struct MenuOpt { std::string what, help, odd; bool host; std::vector<std::string> pick; int now;  int grp = 0; }; struct MenuCrew { unsigned long long id; std::string name; int may, linked; }; struct MenuPlan { std::string name, title, state; };
struct MenuLay { std::string name, what; bool big, shut = false; int small; std::vector<std::pair<std::string, int>> parts; };      // a layout; parts: what can be set up by itself; small: how many pieces its small version has
struct Menu { bool opti = true; int tab = 0, capture = -1, cards = -1, may = 2; bool host = true, know = true; std::vector<MenuKey> keys; std::vector<MenuOpt> opts; std::vector<MenuCrew> crew; std::vector<std::pair<std::string, std::string>> site; std::vector<std::string> wrong, ask; std::vector<MenuPlan> plans; std::vector<MenuLay> lays; std::string laying; };      // lays: layouts, name and what is in it
struct PanelView {
    bool open; char kind; std::string name, payload, live;     // kind: M message board, D dispatch board, S scale, B beacon, P location, L loadout bin, H shift board, N site plan, T the menu
    std::vector<std::pair<int, std::string>> places; int line; bool changed, closed;
    std::string doneFor, done; std::string marks, keys[5]; int hit; Menu menu; std::map<std::string, int> stock;      // a site plan: which of its pieces stand, for which setting; what the own plants have ready
};
static const char SEP = '~';                                   // between the fields of a payload
inline std::vector<std::string> Fields(const std::string& s, size_t n) { std::vector<std::string> o; size_t a = 0; while (o.size() < n) { const size_t b = s.find(SEP, a); if (b == std::string::npos) { o.push_back(a <= s.size() ? s.substr(a) : ""); break; } o.push_back(s.substr(a, b - a)); a = b + 1; } o.resize(n); return o; }
inline std::string Joined(const std::vector<std::string>& f) { std::string o; for (size_t k = 0; k < f.size(); k++) o += (k ? std::string(1, SEP) : "") + f[k]; return o; }
struct Live { char c; const char* what; }; static const Live LIVE[] = { { 'w', "Tonnes" }, { 'm', "m3" }, { 'g', "Target" }, { 'n', "Loads" }, { 'p', "MW" } };      // small letters stand for a number that keeps itself up to date
static const char* const PRESET[] = { "SLOW DOWN~TRUCKS~CROSSING", "STOP~BLASTING~AHEAD", "ROAD WORK~AHEAD~", "TRUCKS ONLY~~", "NO ENTRY~~", "ONE WAY~~", "WEIGH IN~STOP ON~THE SCALE", "LOAD w T~TARGET g T~n LOADS", "POWER~p MW~", "WELCOME~TO THE~SITE", "WATCH OUT~CRANE AT~WORK", "KEEP OUT~~" };
static const char* const COLOURS[5] = { "Amber", "Red", "Blue", "Green", "White" };
static const char* const WHENS[6] = { "Always", "Machine near it runs", "Truck on the scale", "Target reached", "Off", "" };
static const char* const ARROWS[5] = { "By itself", "Left", "Right", "Ahead", "Turn back" };
static const size_t MSG_LONG = 12, DSP_LONG = 9;
void PanelDraw(const MLImGui& g, PanelView& v);
