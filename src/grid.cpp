#include <set>
// Grid and Contracts, an add-on for the Steel Building Kit. Works out from where the pieces stand what is built and what is
// joined, shares out the power, draws the cables, turns the rotors and pays the host's account.
// Finding the account: after the Mod Loader's src/luau_bridge.cpp, MIT License, Copyright (c) 2026 veilednet.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <map>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <functional>
#include "frame.h"
#include "modloader.h"
#include "site_build_api.h"
#include "grid_slots.h"
#include "longset.h"
#include <array>
#include "addon.h"
static const char* const MOD = "stl_grid_code";
static const MLApi* ml;
static const double PI = 3.14159265358979;
#include "sound.h"
static auto places_x = growOf(PLACES);      // and those of add-ons (addon.h)
#define PLACES places_x

// ---- rules
static const double SPAN[3] = { 60, 100, 150 },                                         // low, medium, high voltage
    DROP = 40, DROP_T = 70, YARD = 25, ROW = 14, LAMPS = 35, INTAKE_REACH = 80;   // m, on the map
static const double SELL = 80, BUY = 100, FUEL = 90;                                    // $ for 1 MW for 1 minute
static const double CARRY[3] = { 3, 12, 60 };                                           // MW the office's own line can sell
static const double WIND_MW = 3, SOLAR_MW = 0.3, GENSET_MW = 2, HYDRO_MW = 10, HYDRO_PER_M = 0.6;
static const double STEAM_MW = 25, BOX_MWMIN = 250, FEED_REACH = 20, WATER_REACH = 80, COAL_PRICE = 1000;   // a box: 10 minutes at full power

enum Kind { K_LINE, K_OFFICE, K_WIND, K_SOLAR, K_HYDRO, K_GENSET, K_TRAFO, K_SWGEAR, K_BUSBAR, K_USER, K_STEAM, K_MTRAFO, K_MFRAME, K_LPANEL, K_WHEEL, K_OTHER };      // K_OTHER: an add-on's, that makes power
struct User { const char* id; const char* what; double mw, pay; double makes; int volt; bool waits; const char* sound; double loud; double cable[3]; };      // from makes on: of an add-on's alone; sound is NULL in ours
static const User USERS[] = { { "stl_crusher", "Jaw crusher", 2.0, 260 }, { "stl_screen", "Screen deck", 0.5, 90 },
    { "stl_belt", "Conveyor", 0.1, 20 }, { "stl_winder", "Winder", 1.5, 240 }, { "stl_pump", "Pump station", 0.3, 60 }, { "stl_load", "Coal loader", 0.3, 0 }, { "stl_chip", "Log processor", 0.8, 0 }, { "stl_incline", "Inclined conveyor", 0.1, 20 }, { "stl_lamp", "Street light", 0.05, 0 }, { "stl_mast", "Light mast", 0.1, 0 }, { "stl_stk", "Stacker", 0.2, 0 },
    { "stl_cv24", "Conveyor section", 0.1, 20 }, { "stl_cvr", "Ramp conveyor", 0.08, 10 }, { "stl_sort", "Sorting station", 0.6, 0 }, { "stl_sell", "Sales silo", 0.3, 0 }, { "stl_mill", "Steelworks", 2.0, 0 }, { "stl_fab", "Workshop", 0.6, 0 }, { "stl_cast", "Precast plant", 0.6, 0 }, { "stl_stkb", "Large stacker", 0.5, 0 }, { "stl_cv12", "Conveyor section", 0.05, 10 }, { "stl_cv6", "Conveyor section", 0.03, 5 }, { "stl_pjack", "Pumpjack", 0.15, 0 }, { "stl_oheat", "Refinery", 1.5, 0 }, { "stl_orack", "Loading rack", 0.1, 0 }, { "stl_odep", "Fuel depot", 0.1, 0 }, { "stl_oburn", "Oil burner", 0.2, 0 }, { "stl_press", "Coal press", 1.0, 0 }, { "stl_scr", "Scale board", 0.02, 0 }, { "stl_sig", "Loader signal", 0.02, 0 }, { "stl_msg", "Message board", 0.05, 0 }, { "stl_dsp", "Dispatch board", 0.05, 0 }, { "stl_shf", "Shift board", 0.05, 0 }, { "stl_lo_l", "Loadout bin", 0.4, 0 }, { "stl_lo2_l", "Large loadout bin", 0.6, 0 } };

static auto users_x = growOf(USERS);
#define USERS users_x
struct Node { int i; Kind kind; const User* user; const User* gen; double at[3]; float yaw; int volt; int up; double mw; bool on; int links, drops; double wire[3]; bool wired, paid; double cap; int station; double drop, flow; bool tx; double txAt[3]; float txYaw; std::string name; };   // wire: where its cable ends
struct Edge { int a, b; double d; };                           // a drop: a is the pole
struct Totals { double wind, solar, hydro, steam, genset, other, used, wanted, sold, bought, perMin; int offices, idle; };

static SBPlaced all[2048];                                 // the texts in it are good only in the tick that asked: nothing outside the once-a-second survey reads them
static std::vector<int> hostOf;
static std::vector<Node> nodes;
struct Cable { int pole, phases, to; double a[3][3], b[3][3], sag; };         // one cable or three, drawn by this pole, three pieces each
static std::vector<Edge> lines, rows; static std::vector<Cable> drops;
static std::vector<std::string> problems;
struct Up { std::string name; char id[24]; double at[3]; float yaw; }; static std::vector<Up> up_;      // pieces with a moving belt, bolted up
static int boltedUp; static std::map<std::string, int> built;             // how many of each piece are bolted up
static Totals now_;
// ---- coal power stations
struct Station { std::string name; double at[3]; float yaw; std::string missing; bool gen, water; int boxes; double coal, mw, load, minutes, pile; };   // pile: MW minutes lying in its bunkers   // coal: full boxes' worth in reach
struct Heat { double heat; bool stop; double hopper; };         // hopper: MW minutes taken from a bunker and not burned yet
static std::vector<std::array<double, 3>> hvLive; static std::vector<Station> stations; static std::map<std::string, Heat> heats; static std::map<std::string, double> coal;   // coal: how full each box is, 0 to 1
static int coalReady, bunkersOn; static double bill; static std::vector<std::string> filling;
static double powered(const char* id) { double k = 0; for (auto& n : nodes) if (n.user && n.on && n.paid && !strcmp(n.user->id, id)) k++; return k; }   // on the office's own lines

static double flat(const double* a, const double* b) { return hypot(a[0] - b[0], a[2] - b[2]); }
static double turn(double a, double b) { double d = fmod(fabs(a - b), 2 * PI); return d > PI ? 2 * PI - d : d; }
static bool starts(const char* s, const char* p) { return !strncmp(s, p, strlen(p)); }

// 1 bolted at every end, 0 not, -1 the kit cannot say (an older one)
static int bolted(const char* name) {
    static int (*f)(const char*) = NULL; static int tries = 0;
    if (!f && tries < 200) { tries++; HMODULE m = GetModuleHandleW(L"stl_steel_code.dll"); if (!m) m = GetModuleHandleW(L"stl_steel_code.1.dll"); if (m) f = (int (*)(const char*))(void*)GetProcAddress(m, "STL_BoltedV1"); }
    return f ? f(name) : -1;
}

// ---- wind: from the clock on the wall, so every player's rotors turn alike
static double Wind() {
    FILETIME ft; GetSystemTimeAsFileTime(&ft);
    const double s = (double)(((unsigned long long)ft.dwHighDateTime << 32 | ft.dwLowDateTime) / 10000 % 864000000ull) / 1000;
    const double w = 0.68 + 0.20 * sin(s * 2 * PI / 540) + 0.10 * sin(s * 2 * PI / 200 + 1.3) + 0.05 * sin(s * 2 * PI / 90 + 4);
    return w < 0.3 ? 0.3 : w > 1 ? 1 : w;
}
// where it blows to, as an angle from x to z: it wanders slowly, by the same clock, so flags, smoke and turbines agree in every player's game
static double WindDir() {
    static volatile DWORD at; static volatile double d = 0.6435; const DWORD t = GetTickCount(); if (at && t - at < 100) return d;
    FILETIME f; GetSystemTimeAsFileTime(&f); const double s = fmod((double)(((unsigned long long)f.dwHighDateTime << 32) | f.dwLowDateTime) / 1e7, 1e6); d = 0.6435 + 0.55 * sin(s * 2 * PI / 1000) + 0.25 * sin(s * 2 * PI / 400 + 1.0); at = t ? t : 1; return d;
}
static float Upwind() { const double d = WindDir(); return (float)atan2(-cos(d), -sin(d)); }      // a turbine looks into it

// ---- what is built
static bool freeToo(const char* id) { return !strcmp(id, "stl_busbar") || !strcmp(id, "stl_hopper") || !strcmp(id, "stl_ftank") || !strcmp(id, "stl_mast") || !strcmp(id, "stl_belt"); }   // these count without a base too
static int find(std::vector<int>& p, int x) { while (p[x] != x) x = p[x] = p[p[x]]; return x; }
static void Stands(int n, const std::vector<signed char>& ok);
static std::set<std::string> alienHosts; static bool hostToo(const char* id) { return !alienHosts.empty() && alienHosts.count(id); }      // pieces of the game or of CZ that something of an add-on stands on
static void Survey(int n, bool host) {
    hostOf.assign(n, -1); built.clear(); nodes.clear(); lines.clear(); drops.clear(); rows.clear(); problems.clear();
    std::unordered_map<std::string, std::vector<int>> by;
    for (int i = 0; i < n; i++) if (!all[i].moving && (ours(all[i].id) || hostToo(all[i].id)) && all[i].at[1] < 500) by[all[i].id].push_back(i);
    for (const Place& s : PLACES) {
        auto P = by.find(s.piece), H = by.find(s.host);
        if (P == by.end() || H == by.end()) continue;
        for (int h : H->second) {
            double t[3]; SB_World(all[h].at, all[h].yaw, s.p, t);
            for (int p : P->second) {
                if (hostOf[p] >= 0 || fabs(all[p].at[0] - t[0]) > 0.4 || fabs(all[p].at[2] - t[2]) > 0.4 || fabs(all[p].at[1] - t[1]) > 0.4) continue;
                if (turn(all[p].yaw, all[h].yaw + s.yaw) < 0.15) hostOf[p] = h;
            }
        }
    }
    static std::unordered_map<std::string, bool> pieceIs; static size_t pieceOf; if (pieceOf != std::size(PLACES)) pieceIs.clear(), pieceOf = std::size(PLACES);
    auto isPiece = [&](int i) { auto w = pieceIs.emplace(all[i].id, false); if (w.second) for (const Place& s : PLACES) if (!strcmp(s.piece, all[i].id)) w.first->second = true; return w.first->second; };
    std::vector<signed char> ok(n, -1);
    for (auto& b : by) {
        const bool piece = isPiece(b.second[0]);
        for (int i : b.second) ok[i] = !piece || (hostOf[i] < 0 && freeToo(b.first.c_str())) ? 1 : hostOf[i] >= 0 && (!host || bolted(all[i].name) != 0) ? 2 : 0;    // 2: if its host is
    }
    for (int k = 0; k < 8; k++) for (int i = 0; i < n; i++) if (ok[i] == 2 && hostOf[i] >= 0 && ok[hostOf[i]] != 2) ok[i] = ok[hostOf[i]] == 1;
    boltedUp = 0; for (auto& b : by) for (int i : b.second) if (ok[i] == 1) built[b.first]++, boltedUp += hostOf[i] >= 0;
    static const std::vector<int> none_; auto ofKind = [&](const char* id) -> const std::vector<int>& { auto f = by.find(id); return f == by.end() ? none_ : f->second; };      // looks, and adds nothing: 'by' is being gone through
    for (auto& b : by) for (int i : b.second) {
        if (ok[i] != 1) continue;
        const char* id = all[i].id; Node q = {}; q.i = i; q.name = all[i].name; q.yaw = all[i].yaw; memcpy(q.at, all[i].at, sizeof q.at);
        if (!strcmp(id, "stl_gpole")) q.kind = K_LINE;
        else if (!strcmp(id, "stl_mpole")) { q.kind = K_LINE; q.volt = 1; }
        else if (!strcmp(id, "stl_mtrafo")) q.kind = K_MTRAFO;
        else if (!strcmp(id, "stl_tarm")) { q.kind = K_LINE; q.volt = 2; }
        else if (!strcmp(id, "stl_mframe")) q.kind = K_MFRAME;
        else if (!strcmp(id, "stl_lpanel")) q.kind = K_LPANEL;
        else if (!strcmp(id, "stl_office")) q.kind = K_OFFICE;
        else if (!strcmp(id, "stl_rotor")) q.kind = K_WIND;
        else if (!strcmp(id, "stl_sol")) q.kind = K_SOLAR;
        else if (!strcmp(id, "stl_hyd_t")) q.kind = K_HYDRO;
        else if (!strcmp(id, "stl_wheel")) q.kind = K_WHEEL;
        else if (!strcmp(id, "stl_genset")) q.kind = K_GENSET;
        else if (!strcmp(id, "stl_tp_gen")) q.kind = K_STEAM;
        else if (!strcmp(id, "stl_trafo")) q.kind = K_TRAFO;
        else if (!strcmp(id, "stl_swgear")) q.kind = K_SWGEAR;
        else if (!strcmp(id, "stl_busbar")) q.kind = K_BUSBAR;
        else { for (const User& u : USERS) if (!strcmp(u.id, id)) { if (u.makes > 0) q.kind = K_OTHER, q.gen = &u; else q.kind = K_USER, q.user = &u; } if (!q.user && !q.gen) continue; const User* u = q.user ? q.user : q.gen; if (u->sound) SB_World(q.at, q.yaw, u->cable, q.wire); }
        // where the cable is clamped, in the piece
        static const struct { const char* id; double p[3]; } CLAMP[] = { { "stl_scr", { 0, 4.7, -0.1 } }, { "stl_sig", { 0, 3.2, -0.1 } }, { "stl_msg", { 0, 4.6, -0.12 } }, { "stl_dsp", { 0, 4.6, -0.12 } }, { "stl_wheel", { 0, 3.05, -1.55 } }, { "stl_shf", { 0, 5.7, -0.16 } }, { "stl_lo_l", { -5.3, 11.25, 0 } }, { "stl_lo2_l", { -9.9, 17.05, 0 } }, { "stl_sol", { 2.4, 2.45, -1.2 } }, { "stl_tp_gen", { 1.5, 3.6, 0 } }, { "stl_load", { 2.4, 9.3, 0 } }, { "stl_chip", { -0.4, 2.5, -1.7 } }, { "stl_lamp", { 0, 9.02, 0 } }, { "stl_mast", { 0, 8.9, 0 } }, { "stl_incline", { 1.0, 4.2, 0 } }, { "stl_stk", { -0.75, 1.4, -0.5 } }, { "stl_hyd_t", { 0, 2.2, 2.25 } }, { "stl_genset", { 0, 2.6, 2.8 } },
            { "stl_trafo", { 0.75, 4.1, 0 } }, { "stl_swgear", { 1.35, 2.3, 0 } }, { "stl_busbar", { 2, 5.2, 0 } }, { "stl_office", { 2.56, 6.35, 0 } }, { "stl_crusher", { 1.35, 3.1, 0 } },
            { "stl_screen", { 1.4, 2.3, 0 } }, { "stl_belt", { 1.65, 1.06, 0 } }, { "stl_winder", { 0, 3.05, 0 } }, { "stl_pump", { 0, 2.5, 2 } }, { "stl_cv24", { 0.75, 1.25, 10.2 } }, { "stl_cvr", { 0.6, 3.6, 0.8 } }, { "stl_mill", { -2.85, 2.35, -2.0 } }, { "stl_fab", { -2.9, 4.65, 4.9 } }, { "stl_cast", { -2.9, 4.65, 4.9 } }, { "stl_sort", { -2.2, 3.7, 2.4 } }, { "stl_sell", { 0, 9.35, -2.1 } }, { "stl_stkb", { -1.4, 1.85, 0 } }, { "stl_cv12", { -0.72, 1.25, 4.4 } }, { "stl_cv6", { -0.72, 1.25, 1.4 } }, { "stl_pjack", { -0.6, 1.55, -3.9 } }, { "stl_oheat", { -1.2, 2.75, 1.55 } }, { "stl_orack", { 0, 1.9, 0 } }, { "stl_odep", { 0, 2.9, -1.7 } }, { "stl_oburn", { -1.1, 1.45, 0.9 } }, { "stl_press", { -0.9, 6.45, 0.3 } } };
        for (auto& c : CLAMP) if (!strcmp(c.id, id)) SB_World(q.at, q.yaw, c.p, q.wire);
        if (q.kind == K_WIND) {                                // on the tower, over the trucks, on the side of the pole (see Share)
            int f = i; for (int k = 0; k < 8 && hostOf[f] >= 0; k++) f = hostOf[f];
            memcpy(q.at, all[f].at, sizeof q.at); memcpy(q.wire, q.at, sizeof q.wire); q.wire[1] += 9.3;
            for (int k : ofKind("stl_wtrafo")) if (ok[k] == 1 && hostOf[k] == f) { q.tx = true; memcpy(q.txAt, all[k].at, sizeof q.txAt); q.txYaw = all[k].yaw; }      // its own transformer: the line comes down to that
        }
        if (q.kind == K_LINE && !q.volt) for (int k : ofKind("stl_ptrafo")) q.tx |= ok[k] == 1 && hostOf[k] == i;
        nodes.push_back(q);
    }
    Stands(n, ok);
    static const struct { const char* id; const char* what; } PARTS[] = { { "stl_tp_boil1", "furnace block" }, { "stl_tp_boil2", "upper boiler" }, { "stl_tp_drum", "steam drum" }, { "stl_tp_feed", "coal feeder" },
        { "stl_tp_duct", "ash filter" }, { "stl_tp_st3", "stack" }, { "stl_tp_turb", "turbine" }, { "stl_tp_gen", "generator" }, { "stl_tp_pipe", "steam main" }, { "stl_tp_cool", "cooling tower" } };
    up_.clear(); for (const char* id : { "stl_belt", "stl_incline", "stl_cv12", "stl_cv6", "stl_stk", "stl_chip", "stl_tp_feed", "stl_cv24", "stl_cvr", "stl_stkb" }) for (int i : by[id]) if (ok[i] == 1) { Up u; u.name = all[i].name; snprintf(u.id, sizeof u.id, "%s", id); memcpy(u.at, all[i].at, sizeof u.at); u.yaw = all[i].yaw; up_.push_back(u); }
    stations.clear();
    for (int i : by["stl_tp_base"]) {
        Station t = {}; t.name = all[i].name; memcpy(t.at, all[i].at, sizeof t.at); t.yaw = all[i].yaw;
        for (auto& p : PARTS) { bool up = false; for (int k : by[p.id]) { int f = k; for (int c = 0; c < 8 && hostOf[f] >= 0; c++) f = hostOf[f]; if (f == i && ok[k] == 1) { up = true; if (!strcmp(p.id, "stl_tp_gen")) t.gen = true; } } if (!up) t.missing += (t.missing.empty() ? "" : ", ") + std::string(p.what); }
        stations.push_back(t);
    }
    // the same order in every player's game
    std::sort(nodes.begin(), nodes.end(), [](const Node& a, const Node& b) { return strcmp(all[a.i].name, all[b.i].name) < 0; });
    for (Node& q : nodes) { q.station = -1; if (q.kind == K_STEAM) for (int k = 0; k < (int)stations.size(); k++) if (stations[k].name == all[hostOf[q.i]].name) q.station = k; }
}
// a point of the world, in a piece
static void Local(const double* at, float yaw, const double* w, double* o) { const double C = cos(yaw), S = sin(yaw), x = w[0] - at[0], z = w[2] - at[2]; o[0] = x * C - z * S; o[1] = w[1] - at[1]; o[2] = x * S + z * C; }
static bool buyCoal;                                          // the setting: loaders buy what no press makes, and new boxes come full
static double level_(int i) { auto it = coal.find(all[i].name); return it == coal.end() ? buyCoal && !strcmp(all[i].id, "stl_fuel") : it->second; }
static const double WOOD_M3 = 5;                               // m3 of cut wood on a pallet, a fifth of a coal box's worth
static bool fuelThing(const char* id) { return id[0] == 's' && id[1] == 't' && id[2] == 'l' && id[3] == '_' && (id[4] == 'f' || id[4] == 'p') && (!strcmp(id, "stl_fuel") || !strcmp(id, "stl_pallet")); }
static double sizeOf_(int i) { return !strcmp(all[i].id, "stl_fuel") ? 1 : 0.2; }     // in coal boxes

// ---- who is joined to whom, and who gets what
static double reachOf(const Node& p) { return p.tx ? DROP_T : DROP; }      // how far off a pole's machines may stand
static bool lightsOff; static bool light(const Node& q) { return q.user && (!strcmp(q.user->id, "stl_lamp") || !strcmp(q.user->id, "stl_mast")); }
static std::map<std::string, double> dropTo;                  // how high above the foot of a stacker its load lands: its heap, or the bed of a truck
static std::map<std::string, double> starved;                 // wired, but its line had nothing left a second ago: the MW it needs
static int voltOf(Kind k); static int voltOf(const Node& q) { return q.gen ? q.gen->volt : q.user && q.user->sound ? q.user->volt : voltOf(q.kind); }
// what a mod's own code says of its machine: how hard it works, 0 to 1. For as long as it keeps saying so
struct Share_ { double share; DWORD till; }; static std::map<std::string, Share_> shares; static SRWLOCK shareLock = SRWLOCK_INIT;
static double shareOf(const std::string& name, const User* u) { if (!u || !u->sound) return 1; AcquireSRWLockShared(&shareLock); auto q = shares.find(name); const double v = q != shares.end() && (int)(q->second.till - GetTickCount()) > 0 ? q->second.share : u->waits ? 0 : 1; ReleaseSRWLockShared(&shareLock); return v; }
static double needs(const Node& q) { return lightsOff && light(q) ? 0 : q.user->sound ? q.user->mw * shareOf(q.name, q.user) : q.user->mw; }
static int voltOf(Kind k) { return k == K_STEAM ? 2 : k == K_WIND || k == K_HYDRO ? 1 : 0; }      // the line each machine takes
static const char* const LINE[3] = { "a wooden line pole", "a medium line pole", "a tower" };
static void say(const std::string& s) { if (std::find(problems.begin(), problems.end(), s) == problems.end()) problems.push_back(s); }
// ---- fuel bunkers: open ground between three walls. The Mod Loader's scripts can look at the ground and take from it; this DLL cannot, so
// it leaves questions that the bunker's own small script picks up (stl_bunker_step.luau) and answers
// what: 1 look, 2 take (radius a, depth b), 3 lay (radius a, height b, material c), and about the piece that owns the question, in its own
// frame: 4 is something solid at x, z and height c (a across, b along), 5 how deep is the water (a, b: the same place on the site), 6 people
struct Ask { int id, what; double x, z, a, b, c; bool own; double ox, oz; std::string text; };         // 7 have one delivered, 8 take one off the site: which, in text
struct Reply { double v, extra; std::string text; };
static std::string Stopped(const std::string& feed);           // quarry.h
struct Bunker { double at[3]; float yaw; double h[54], worth[54], m3, energy, other; std::string waste; int left, dig; double digWorth, wait, silent, held; bool looked, heard; int empty, turn; bool rock, linked, big; std::string mat[54], digMat[6]; std::map<std::string, double> got; bool crusher; int ends; std::string stopped; };
static std::map<std::string, Bunker> bunkers; static std::vector<Ask> asks; static std::map<int, std::pair<std::string, int>> asked; static std::map<std::string, std::vector<std::pair<int, Reply>>> told;      // answers for the chippers, the stackers and the intakes, by name
// the site's own number of each material, once one was seen
static std::map<std::string, int> numbers; static int askId; static SRWLOCK askLock = SRWLOCK_INIT; static double crushedOf(const std::string& m);
static std::vector<std::pair<std::string, double>> fuels;      // material, MW minutes in a cubic metre
static void Fuels() {
    static std::string had = "?"; char v[256] = ""; ml->Setting(MOD, "fuels", v, sizeof v); if (had == v) return; had = v; fuels.clear();
    for (char* p = strtok(v, ","); p; p = strtok(0, ",")) { char m[48]; double w; if (sscanf(p, " %47s %lf", m, &w) == 2 && w > 0 && w <= 1000) { for (char* q = m; *q; q++) *q = (char)tolower(*q); fuels.push_back({ m, w }); } }
    if (fuels.empty()) fuels = { { "duff", 10 }, { "topsoil", 4 } };
}
static double worthOf(const std::string& m) { for (auto& f : fuels) if (f.first == m) return f.second; return 0; }
// 9 by 6 looks, over 10 by 7.5 m, set over a little each time so that no place is missed
static void spot(int k, int turn, double* p) { static const double J[5][2] = { { 0, 0 }, { 0.5, 0.5 }, { -0.5, 0.4 }, { 0.4, -0.5 }, { -0.4, -0.4 } }; p[0] = -4.5 + k % 9 * 1.125 + J[turn % 5][0]; p[1] = 0; p[2] = -3.5 + k / 9 * 1.25 + J[turn % 5][1]; }
static void put(const std::string& name, int k, const Ask& a) { asks.push_back(a); asks.back().id = ++askId; asked[askId] = std::make_pair(name, k); }
static void putOwn(int i, int k, int what, double x, double z, double a, double b, double c) { Ask q = { 0, what, x, z, a, b, c, true, all[i].at[0], all[i].at[2] }; put(all[i].name, k, q); }
static bool NextAsk(Ask* a, double px = 1e9, double pz = 1e9) {    // the first that this piece may answer
    AcquireSRWLockExclusive(&askLock); bool any = false;
    for (size_t k = 0; k < asks.size(); k++) if (!asks[k].own || hypot(asks[k].ox - px, asks[k].oz - pz) < 0.5) { *a = asks[k]; asks.erase(asks.begin() + k); any = true; break; }
    ReleaseSRWLockExclusive(&askLock); return any;
}
static void ours(std::string& m) { for (char& c : m) c = (char)tolower(c); if (!m.compare(0, 9, "rusty_ore")) m = "ironstone"; else if (!m.compare(0, 8, "blue_ore")) m = "azurite"; }      // the game's own names of the two ores
static void Answer(int id, double v, const char* text, double extra = -1) {
    AcquireSRWLockExclusive(&askLock);
    if (text[0] && extra >= 0 && extra < 256) { std::string m = text; ours(m); if (!numbers.count(m)) { numbers[m] = (int)extra; ml->Log(MOD, "this site's %s is material %d", m.c_str(), (int)extra); } }
    auto it = asked.find(id);
    if (it != asked.end()) {
        const std::string who = it->second.first; auto f = bunkers.find(who); const int k = it->second.second; asked.erase(it);
        if (f == bunkers.end()) told[who].push_back({ k, Reply{ v, extra, text } });
        if (f != bunkers.end()) {
            Bunker& b = f->second; b.silent = 0; if (!b.heard) ml->Log(MOD, "%s: its script answers. Ground %.2f m, %s", f->first.c_str(), v, text); b.heard = true;
            if (k < 0) { b.dig = std::max(0, b.dig - 1); const double m3 = v > 0 && v < 100 ? v : 0; static int told; if (told++ < 5) ml->Log(MOD, "fuel bunker: took %.2f m3", v); if (b.rock) b.got[b.digMat[std::min(5, -k - 1)]] += m3; else b.held += m3 * b.digWorth; b.wait = b.linked ? 0.2 : 1; b.empty = m3 > 0.001 ? 0 : b.empty + 1; }
            else { std::string m = text; ours(m); b.h[k] = v > -1e5 ? v - b.at[1] : 0; b.worth[k] = m.empty() ? 0 : b.rock ? 1 : worthOf(m); b.mat[k] = m; if (!b.worth[k] && b.h[k] > 0.15 && !m.empty()) b.waste = m; if (b.left > 0) b.left--; }
        }
    }
    ReleaseSRWLockExclusive(&askLock);
}
static int LuaAsk(void* L) {
    const MLLuau* l = ml->luau; Ask a; const double px = l->type(L, 1) == 3 ? l->checknumber(L, 1) : 1e9, pz = l->type(L, 2) == 3 ? l->checknumber(L, 2) : 1e9;
    if (!NextAsk(&a, px, pz)) { l->pushnil(L); return 1; }
    l->pushinteger(L, a.id); l->pushinteger(L, a.what); l->pushnumber(L, a.x); l->pushnumber(L, a.z); l->pushnumber(L, a.a); l->pushnumber(L, a.b); l->pushnumber(L, a.c); l->pushstring(L, a.text.c_str()); return 8;
}
static int LuaTell(void* L) {
    const MLLuau* l = ml->luau; const int id = l->checkinteger(L, 1); const double v = l->checknumber(L, 2); const char* t = l->checklstring(L, 3, 0);
    const double e = l->type(L, 4) == 3 ? l->checknumber(L, 4) : -1; Answer(id, v, t ? t : "", e); return 0;
}
static bool ownerAlive(const std::string& name) { for (auto& a : asked) if (a.second.first == name) return true; return false; }
// a list "name number, name number" out of the settings
static void Pairs(const char* setting, std::string& had, std::vector<std::pair<std::string, double>>& out, std::vector<std::pair<std::string, double>> usual) {
    char v[256] = ""; ml->Setting(MOD, setting, v, sizeof v); if (had == v && !out.empty()) return; had = v; out.clear();
    for (char* p = strtok(v, ","); p; p = strtok(0, ",")) { char m[48]; double w; if (sscanf(p, " %47s %lf", m, &w) == 2 && w > 0 && w <= 1000) { for (char* q = m; *q; q++) *q = (char)tolower(*q); out.push_back({ m, w }); } }
    if (out.empty()) out = usual;
}
// ---- the rock feed: a bunker whose pile goes through the crusher and comes out under the stackers
static std::vector<std::pair<std::string, double>> recipe;     // material, m3 of product out of one
struct Ran { std::string name; double at[3]; float yaw; int kind; bool big; };     // 0 conveyor, 1 stacker, 2 crusher, 3 screen, 4 press, 5 sorting station, 6 sales silo, 7 winder, 8 steelworks, 9 precast plant, 10 workshop: those that ran a second ago
static std::vector<Ran> ran; static std::map<std::string, std::map<std::string, double>> due;      // m3 on the way to each stacker, by material
static std::map<std::string, std::pair<int, double>> carrying;           // conveyors with something on them: which way, and for how many seconds more
static double dueOf(const std::string& n) { double t = 0; for (auto& d : due[n]) t += d.second; return t; }
                                        // m3 made and not yet laid
static double GravelRoom(const std::string& press); static void GiveGravel(const std::string& press, double m3);
struct Way { std::vector<int> from, via, ends; bool crusher, screen; };      // the way from a source over the belts to each end: quarry.h
static Way WayOf(const std::string& source, const double* at); static bool CanGo(const Way& w, const std::string& m); static bool HasPlace(const Way& w, const std::string& m);
static double Unload(const double* at, float yaw, bool big, double sec, const std::function<bool(const std::string&)>& goes, std::string* what);
static void SendOff(const Way& w, std::map<std::string, double>& got); static void Quarry(double sec); static double minedOf(); static void RecallSorters();
static bool stacks(const User* u) { return u && (!strcmp(u->id, "stl_stk") || !strcmp(u->id, "stl_stkb")); }
static double crushedOf(const std::string& m) { for (auto& f : recipe) if (f.first == m) return f.second; return 0; }
static void Dig(int n, double sec) {                           // once a second, on the host
    Fuels(); { static std::string had = "?"; Pairs("crush", had, recipe, { { "rock", 1.1 }, { "moraine", 1 }, { "concrete", 1 }, { "dirt", 0.5 } }); } bunkersOn = 0; std::map<std::string, bool> here;
    AcquireSRWLockExclusive(&askLock);
    for (int i = 0; i < n; i++) if ((!strcmp(all[i].id, "stl_bunker") || !strcmp(all[i].id, "stl_feed") || !strcmp(all[i].id, "stl_dump")) && !all[i].moving) {
        here[all[i].name] = true; Bunker& b = bunkers[all[i].name]; if (flat(b.at, all[i].at) > 0.05 || fabs(b.at[1] - all[i].at[1]) > 0.05) { const double keep = b.held; b = Bunker(); b.held = keep; }
        memcpy(b.at, all[i].at, sizeof b.at); b.yaw = all[i].yaw; b.rock = strcmp(all[i].id, "stl_bunker") != 0; const double big = !strcmp(all[i].id, "stl_dump") ? 1.5 : 1; b.big = big > 1;      // the tip for haul trucks is half as large again each way
        int st = -1; if (!b.rock) for (size_t k = 0; k < stations.size(); k++) { double h[3]; const double hopper[3] = { -16.8, 0, -1 }; SB_World(stations[k].at, stations[k].yaw, hopper, h); if (flat(h, b.at) <= FEED_REACH) { st = (int)k; break; } }
        if ((b.left > 0 || b.dig) && (b.silent += sec) > 20) { if (!b.heard) say(b.rock ? "Conveyor feed: its script does not answer" : "Fuel bunker: its script does not answer. Use coal boxes"); if (b.silent > 60) { b.left = b.dig = 0; b.looked = false; b.silent = 0; b.wait = 5; } }
        if (b.left == 0 && b.looked) {                         // every spot seen: what lies here
            b.m3 = b.energy = b.other = 0; for (int k = 0; k < 54; k++) { const double v = std::max(0.0, b.h[k] - 0.05) * 1.125 * 1.25 * big * big; if (b.worth[k] > 0) b.m3 += v, b.energy += v * b.worth[k]; else b.other += v; }
            if (b.other < 0.5) b.waste.clear();
        }
        b.wait -= sec;
        std::vector<std::pair<double, double>> took; std::function<bool(int)> only;
        auto bite = [&](int many) {                                    // take a bite off the highest of it
            for (int part_ = 0; part_ < many; part_++) {
            int k = -1; for (int j = 0; j < 54; j++) if (b.worth[j] > 0 && b.h[j] > 0.06 && (!only || only(j)) && (k < 0 || b.h[j] > b.h[k])) { double q[3]; spot(j, b.turn, q); bool clear = true; for (auto& t : took) clear &= hypot(q[0] - t.first, q[2] - t.second) * big > 3.3 * big; if (clear) k = j; }
            if (k < 0) return;
            double p[3], w[3]; spot(k, b.turn, p); took.push_back({ p[0], p[2] }); p[0] *= big; p[2] *= big; SB_World(b.at, b.yaw, p, w);
            // a wide one only where the pile is deep all round, or it would go into the ground beside it
            double least = b.h[k]; for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { const int X = k % 9 + dx, Z = k / 9 + dz; const bool in = X >= 0 && X < 9 && Z >= 0 && Z < 6; least = std::min(least, in && b.worth[Z * 9 + X] > 0 ? b.h[Z * 9 + X] : 0.0); }
            Ask a = { 0, 2, w[0], w[2], (least > 0.3 ? 1.6 : 0.7) * big, least > 0.3 ? std::min(0.45, least) : std::min(0.4, b.h[k] * 0.75) }; b.digWorth = b.worth[k]; b.digMat[part_] = b.mat[k]; b.dig = part_ + 1; b.silent = 0; put(all[i].name, -1 - part_, a); b.looked = false;
            }
        };
        if (b.rock) {
            // where the belts lead from here. Unlinked pieces near by still work, slowly: conveyors within 20 m, each on to the next within 14, stackers within 20 of one
            Way w = WayOf(all[i].name, b.at); b.linked = !w.ends.empty(); b.stopped = b.linked ? std::string() : Stopped(all[i].name);
            if (!b.linked) {
                std::vector<int> line; std::fill(w.from.begin(), w.from.end(), -2);
                for (size_t k = 0; k < ran.size(); k++) if ((ran[k].kind == 0 && flat(ran[k].at, b.at) <= FEED_REACH) || (ran[k].kind == 1 && flat(ran[k].at, b.at) <= DROP)) w.from[k] = -1, line.push_back((int)k);
                for (size_t q = 0; q < line.size(); q++) { const int a = line[q]; if (ran[a].kind == 1) { w.ends.push_back(a); continue; } for (size_t k = 0; k < ran.size(); k++) if (w.from[k] == -2 && ran[k].kind < 2 && flat(ran[k].at, ran[a].at) <= (ran[k].kind ? 20.0 : 14.0)) w.from[k] = a, line.push_back((int)k); }
            }
            { std::string m_; const double d = Unload(b.at, b.yaw, b.big, sec, [&](const std::string& m) { return b.got[m] < 1 && CanGo(w, m); }, &m_); if (d > 0) b.got[m_] += d; } SendOff(w, b.got); b.energy = b.m3; b.crusher = w.crusher; b.ends = (int)w.ends.size();
            const std::string me_ = b.big ? "Haul truck tip: " : "Conveyor feed: "; bool goes = false, place = false, mill = false, other_ = false; std::string stuck; only = [&](int j) { return CanGo(w, b.mat[j]); };
            for (int e : w.ends) (ran[e].kind == 4 ? mill : other_) = true;
            for (int j = 0; j < 54; j++) if (b.worth[j] > 0 && b.h[j] > 0.06) { goes |= CanGo(w, b.mat[j]); if (HasPlace(w, b.mat[j])) place = true; else stuck = b.mat[j]; }
            const bool full = b.m3 > 0.3 && b.looked && b.left == 0;
            if (b.m3 > 0.3 && w.ends.empty()) say(me_ + (b.stopped.empty() ? std::string("no running stacker within 40 m, or at the end of a conveyor line") : b.stopped));
            else if (full && !place && mill && !other_) say("Coal press: it takes gravel. A running jaw crusher within 20 m of the feed makes it from rock or dirt");
            else if (full && !goes && !place && !stuck.empty()) say(me_ + "no belt leads anywhere for " + stuck + ". Give the other side of the sorting station a stacker or a silo");
            else if (b.m3 > 0.3 && w.crusher && !numbers.count("gravel") && other_) say(me_ + "it cannot crush before it has seen gravel here. Tip a little in once");
            double waiting = 0; for (int e : w.ends) waiting += dueOf(ran[e].name);
            if (goes && b.left == 0 && b.looked && !b.dig && b.wait <= 0 && (b.linked || waiting < 5)) bite(b.linked ? b.big ? 6 : 4 : 1);
        }
        if (st >= 0) {
            Station& t = stations[st]; Heat& h = heats[t.name]; t.pile += b.energy; if (b.energy > 1 && t.missing.empty()) bunkersOn++;
            if (h.hopper < 30 && !h.stop) { std::string m_; const double d = Unload(b.at, b.yaw, false, sec, [&](const std::string& m) { return worthOf(m) > 0; }, &m_); b.held += d * worthOf(m_); }
            if (b.held > 0) { h.hopper += b.held; b.held = 0; }
            if (b.other > 2 && b.m3 < 0.3) say("Fuel bunker: " + b.waste + " does not burn. Tip duff or topsoil");
            if (b.empty >= 4) say("Fuel bunker: the ground does not give way. See modloader.log");
            if (b.left == 0 && b.looked && !b.dig && b.wait <= 0 && h.hopper < 30 && !h.stop && t.missing.empty()) bite(1);
        }
        if (b.left == 0 && !b.dig && b.wait <= 0) { b.looked = true; b.left = 54; b.silent = 0; b.wait = b.linked && b.energy > 0 ? 0.2 : b.energy > 0 ? 2 : 6; b.turn++; for (int k = 0; k < 54; k++) { double p[3], w[3]; spot(k, b.turn, p); p[0] *= big; p[2] *= big; SB_World(b.at, b.yaw, p, w); Ask a = { 0, 1, w[0], w[2], 0, 0 }; put(all[i].name, k, a); } }
    }
    for (auto it = bunkers.begin(); it != bunkers.end();) if (here.count(it->first)) ++it; else it = bunkers.erase(it);
    if (asks.size() > 2000) { asks.clear(); asked.clear(); }
    ReleaseSRWLockExclusive(&askLock);
}
// ---- the wood chipper. No call of the game's takes a felled tree away, so it opens the ground of its lane under the log, waits for it to
// fall, and closes the ground over it. What was there before and is not after has been chipped
static const int PIT = 9, SPOTS = 30; static const double PIT_R = 2.4, PIT_DEEP = 3.2, CHIPS = 0.5;      // m3 of wood for a spot of log, 30 spots at most
static const double WOOD_PRICE = 150;                           // $ for a cubic metre of firewood
struct Chipper { int pass; double sold; int stage, wait_, got, open; double timer, silent, chips, level; int seen, before; bool there[SPOTS], heard, blind, ask; int floorNo; std::string note; bool ready, busy; double at[3]; float yaw; };
static std::map<std::string, Chipper> chippers; static double logsDone, gravelDone, minedDone;
enum { C_IDLE, C_PEOPLE, C_OPEN, C_FALL, C_UNDER, C_CLOSE, C_SETTLE, C_AFTER };
static void spotOf(int k, double* x, double* z) { *x = k % 2 ? 0.8 : -0.8; *z = -7 + k / 2 * 1.0; }
static std::map<std::string, int> gone;
static std::map<std::string, int> stacking;      // stackers with something on their belt
static double* Account(uintptr_t site);
static void Chip(uintptr_t site, int n, double sec) {
    AcquireSRWLockExclusive(&askLock); std::map<std::string, bool> here;
    for (int i = 0; i < n; i++) if (!all[i].moving && !strcmp(all[i].id, "stl_chip_f")) {
        const std::string name = all[i].name; here[name] = true; Chipper& c = chippers[name]; memcpy(c.at, all[i].at, sizeof c.at); c.yaw = all[i].yaw;
        c.ready = false; for (auto& q : nodes) if (q.user && q.on && q.paid && !strcmp(q.user->id, "stl_chip") && hostOf[q.i] == i) c.ready = true;
        auto world = [&](double x, double z, double* w) { const double p[3] = { x, 0, z }; SB_World(all[i].at, all[i].yaw, p, w); };
        auto pit = [&](int what) { for (int k = 0; k < PIT; k++) { double w[3]; world(0, -7 + k * 1.75, w); Ask a = { 0, what, w[0], w[2], PIT_R, PIT_DEEP, what == 3 ? (double)c.floorNo : 0 }; put(name, 100 + k, a); } c.wait_ = PIT; };
        auto look = [&]() { for (int k = 0; k < SPOTS; k++) { double x, z; spotOf(k, &x, &z); putOwn(i, k, 4, x, z, 0.75, 0.45, 0.32); } c.wait_ = SPOTS; c.got = 0; };
        for (auto& t : told[name]) {
            const int k = t.first; const Reply& p = t.second; c.silent = 0; if (!c.heard) { c.heard = true; ml->Log(MOD, "%s: its script answers", name.c_str()); }
            if (k >= 0 && k < SPOTS) { if (p.v < 0) { if (!c.blind) ml->Log(MOD, "%s: this build cannot say what lies in the lane", name.c_str()); c.blind = true; } c.there[k] = p.v > 0.5; c.got += p.v > 0.5; if (c.wait_) c.wait_--; }
            else if (k >= 100 && k < 100 + PIT) { if (c.wait_) c.wait_--; if (c.stage == C_OPEN) c.open += p.v > 0.5; }
            else if (k == 200) { c.wait_ = 0; c.seen = (int)p.v; }
            else if (k == 201) c.floorNo = p.text.empty() ? -1 : (int)p.extra;
            else if (k == 300) c.chips = std::max(0.0, c.chips - std::max(0.0, p.v)), c.ask = false;
            else if (k == 301) c.level = p.v - all[i].at[1];
        }
        told.erase(name); c.timer -= sec; c.silent += c.wait_ ? sec : 0;
        if (c.silent > 25 && c.stage == C_IDLE) { c.wait_ = 0; c.silent = 0; c.heard = false; c.timer = 5; say("Log processor: its script does not answer"); }
        switch (c.stage) {
        case C_IDLE:
            if (c.wait_) break;
            c.before = c.got; if (c.timer <= 0) { c.timer = 3; look(); double w[3]; world(0, 0, w); Ask a = { 0, 1, w[0], w[2] }; put(name, 201, a); }
            break;
        case C_PEOPLE:
            if (c.wait_) break;
            if (c.seen > 0) { c.stage = C_IDLE; c.note = "Clear the lane first: a machine or a person is in it"; ml->Toast(c.note.c_str()); break; }
            ml->Log(MOD, "%s: %d of %d spots taken, opening the ground", name.c_str(), c.before, SPOTS); c.open = 0; pit(2); c.stage = C_OPEN; break;
        case C_OPEN: if (!c.wait_) { c.timer = 3; c.stage = C_FALL; } break;
        case C_FALL: if (c.timer <= 0) { pit(3); c.stage = C_CLOSE; } break;
        case C_CLOSE: if (!c.wait_) { c.timer = 4; c.stage = C_SETTLE; } break;
        case C_SETTLE: if (c.timer <= 0) { look(); c.stage = C_AFTER; } break;
        case C_AFTER: {
            if (c.wait_) break;
            const int cut = std::max(0, c.before - c.got); c.stage = C_IDLE; c.timer = 3;
            ml->Log(MOD, "%s: pass %d, ground closed (%d of %d places opened), %d spots before, %d after", name.c_str(), c.pass, c.open, PIT, c.before, c.got);
            if (c.pass == 1 && cut * 5 < c.before) { c.note = "The log is still there. Pull it to the middle of the lane"; ml->Toast(c.note.c_str()); break; }
            c.chips += cut * CHIPS; c.note.clear(); if (c.pass == 1) { logsDone += 1; ml->Toast("Cutting"); }
            if (c.got >= 2 && cut > 0 && c.pass < 4) { c.pass++; c.before = c.got; c.stage = C_PEOPLE; c.wait_ = 1; putOwn(i, 200, 6, 0, 0, 3.4, 9.5, 0); }      // what broke off goes through again
            break; }
        }
        // the wood: onto the pallets on the table, one after another, or into a coal box set there. With none there the machine has one brought
        static const double TABLE[3] = { 0, -2.1, 2.1 }; bool taken_[3] = { false, false, false }; int open = -1;
        for (int x = 0; x < n; x++) if (!all[x].moving && fuelThing(all[x].id)) {
            double l[3]; Local(all[i].at, all[i].yaw, all[x].at, l); if (fabs(l[0] - 9.6) > 1.9 || fabs(l[2]) > 3.6 || fabs(l[1]) > 2) continue;
            for (int k = 0; k < 3; k++) taken_[k] |= fabs(l[2] - TABLE[k]) < (sizeOf_(x) < 1 ? 1.6 : 4.0);
            if (level_(x) < 0.999 && (open < 0 || level_(x) > level_(open))) open = x;
        }
        c.busy = false; double m3 = 0; if (c.chips > 0.01 && c.stage == C_IDLE && c.ready) m3 = std::min(0.4 * sec, c.chips);
        if (m3 > 0) {                                          // a box on the table first, then the power station, else the wood merchant
            int st = -1; double near_ = WATER_REACH; for (size_t k = 0; k < stations.size(); k++) if (stations[k].missing.empty() && flat(stations[k].at, all[i].at) < near_) near_ = flat(stations[k].at, all[i].at), st = (int)k;
            if (open >= 0) { const double size = sizeOf_(open) < 1 ? WOOD_M3 : BOX_MWMIN / 10; m3 = std::min(m3, (1 - level_(open)) * size); coal[all[open].name] = level_(open) + m3 / size; gone.erase(all[open].name); c.note = "Filling the box"; }
            else if (st >= 0) { Heat& h = heats[stations[st].name]; if (h.hopper > 600) { m3 = 0; c.note = "The power station has all the wood it can hold"; } else { h.hopper += m3 * 10; c.note = "The wood goes to the power station"; } }
            else { bill -= m3 * WOOD_PRICE; c.sold += m3 * WOOD_PRICE; char b[64]; snprintf(b, sizeof b, "Wood sold: $%.0f so far", c.sold); c.note = b; }
            c.chips -= m3; c.busy = m3 > 0; if (c.chips < 0.01) c.chips = 0;
        }
    }
    for (auto it = chippers.begin(); it != chippers.end();) if (here.count(it->first)) ++it; else it = chippers.erase(it);
    // ---- the stackers lay what came along: the same material that went in
    static double stackWait; stackWait -= sec; static std::map<std::string, double> heaps; static std::map<std::string, std::string> laying; stacking.clear();
    for (auto& q : nodes) if (stacks(q.user) && q.on) {
        const bool big = !strcmp(q.user->id, "stl_stkb"); double w[3]; const double head[3] = { 0, 0, big ? 15.1 : 7.6 }; SB_World(q.at, q.yaw, head, w); auto& mine = due[q.name];
        for (auto& t : told[q.name]) { if (t.first == 0) { const double v = std::max(0.0, t.second.v); double& d = mine[laying[q.name]]; d = std::max(0.0, d - v); gravelDone += v; } if (t.first == 1) heaps[q.name] = dropTo[q.name] = t.second.v - q.at[1]; }
        told.erase(q.name); if (dueOf(q.name) > 0.15) stacking[q.name] = 1, carrying[q.name] = std::make_pair(1, 9.0);
        if (stackWait > 0) continue;
        std::string what; double most = 0.15; for (auto& d : mine) if (d.second > most && numbers.count(d.first)) most = d.second, what = d.first;
        if (what.empty()) continue;
        if (heaps[q.name] > (big ? 7.5 : 3.8)) { say("Stacker: its heap is full. Take some away"); continue; }
        laying[q.name] = what; Ask a = { 0, 3, w[0], w[2], big ? 3.4 : 2.4, std::min(big ? 0.2 : 0.16, most / (big ? 36.3 : 18.1)), (double)numbers[what] }, b = { 0, 1, w[0], w[2] }; put(q.name, 0, a); put(q.name, 1, b);
    }
    if (stackWait <= 0) stackWait = 1;
    ReleaseSRWLockExclusive(&askLock);
}
// ---- the river intakes: real water at the rack, and the ground under the pipe to its turbine
#include "penstock.h"
struct Intake { double at[3], depth, level, wait_; bool known; std::vector<double> ground; std::string turbine; PenWay way; std::vector<PenRod> rods; std::vector<double> madeOf_; double drop; };
static std::map<std::string, Intake> intakes; static bool anyWater;
static bool isHost = true, shared; static double loadsWeighed, tonnesWeighed, loadsExact; static const double WHEEL_MW = 0.5, WHEEL_DEEP = 0.4;
static std::map<std::string, double> wheelDepth;               // how deep each water wheel hangs in the river, by its base
static void River(int n, double sec) {
    char v[16] = ""; ml->Setting(MOD, "water", v, sizeof v); anyWater = !strcmp(v, "any");
    AcquireSRWLockExclusive(&askLock); std::map<std::string, bool> here;
    for (int i = 0; i < n; i++) if (!all[i].moving && !strcmp(all[i].id, "stl_hyd_in")) {
        const std::string name = all[i].name; here[name] = true; Intake& q = intakes[name]; memcpy(q.at, all[i].at, sizeof q.at); static std::map<std::string, std::pair<double, double>> best;
        for (auto& t : told[name]) {
            if (t.first < 6) { auto& b = best[name]; if (t.first == 0) b = std::make_pair(-1.0, 0.0); if (t.second.v > b.first) b = std::make_pair(t.second.v, t.second.extra); if (t.first == 5) { if (!q.known) ml->Log(MOD, "%s: water %.2f m deep at its rack", name.c_str(), b.first); q.known = b.first >= 0; q.depth = b.first; q.level = b.second; } }
            else if (t.first >= 10 && t.first < 10 + PIPE + 1) { q.ground.resize(PIPE + 1, -1e6); q.ground[t.first - 10] = t.second.v; }
        }
        told.erase(name); q.wait_ -= sec; if (q.wait_ > 0) continue;
        q.wait_ = 6; if (ownerAlive(name)) continue;
        for (int k = 0; k < 6; k++) { const double p[3] = { k % 3 * 1.2 - 1.2, 0, k < 3 ? 2.6 : 4.2 }; double w[3]; SB_World(all[i].at, all[i].yaw, p, w); putOwn(i, k, 5, p[0], p[2], w[0], w[2], 0); }
        if (!q.turbine.empty()) for (int k = 0; k <= PIPE; k++) { double x, z; penAt(q.way, k, &x, &z); Ask a = { 0, 1, x, z }; put(name, 10 + k, a); }
    }
    for (auto it = intakes.begin(); it != intakes.end();) if (here.count(it->first)) ++it; else it = intakes.erase(it);
    ReleaseSRWLockExclusive(&askLock);
}
static void Wheels(int n, double sec) {                         // the water under the wheels, like at the intakes
    AcquireSRWLockExclusive(&askLock); std::map<std::string, bool> here; static std::map<std::string, double> best, wait_;
    for (int i = 0; i < n; i++) if (!all[i].moving && !strcmp(all[i].id, "stl_wheel_f")) {
        const std::string name = all[i].name; here[name] = true;
        for (auto& t : told[name]) { double& b = best[name]; if (t.first == 0) b = -1; b = std::max(b, t.second.v); if (t.first == 5) { if (!wheelDepth.count(name)) ml->Log(MOD, "%s: water %.2f m deep under its wheel", name.c_str(), b); wheelDepth[name] = std::max(0.0, b); } }
        told.erase(name); double& w_ = wait_[name]; w_ -= sec; if (w_ > 0 || ownerAlive(name)) continue; w_ = 6;
        for (int k = 0; k < 6; k++) { const double p[3] = { k % 3 * 1.0 - 1.0, 0, k < 3 ? 3.7 : 4.9 }; double w[3]; SB_World(all[i].at, all[i].yaw, p, w); putOwn(i, k, 5, p[0], p[2], w[0], w[2], 0); }
    }
    for (auto it = wheelDepth.begin(); it != wheelDepth.end();) if (here.count(it->first)) ++it; else it = wheelDepth.erase(it);
    ReleaseSRWLockExclusive(&askLock);
}
// steam before the sharing: which boxes each station can reach, and how hot it is. sec: since the last time
static std::vector<std::vector<int>> reach;                    // each station's boxes, the emptiest that still holds coal first
static void Fire(int n, double sec, const std::vector<std::vector<double>>& pumps) {
    std::vector<int> bays, boxes; coalReady = 0; reach.assign(stations.size(), std::vector<int>());
    for (int i = 0; i < n; i++) if (!all[i].moving) { if (!strcmp(all[i].id, "stl_tp_bay")) bays.push_back(i); if (fuelThing(all[i].id)) boxes.push_back(i); }
    for (int x : boxes) for (int b : bays) {
        double l[3]; Local(all[b].at, all[b].yaw, all[x].at, l);
        if (fabs(l[0]) > 6.4 || fabs(l[2]) > (sizeOf_(x) < 1 ? 3.3 : 2.2) || l[1] < -0.3 || l[1] > 2.5) continue;
        if (level_(x) >= 0.9 && sizeOf_(x) == 1) coalReady++;
        for (size_t k = 0; k < stations.size(); k++) { double h[3], hopper[3] = { -16.8, 0, -1 }; SB_World(stations[k].at, stations[k].yaw, hopper, h); if (flat(h, all[b].at) <= FEED_REACH) reach[k].push_back(x); }
        break;
    }
    for (size_t k = 0; k < stations.size(); k++) {
        Station& t = stations[k]; Heat& h = heats[t.name];
        std::sort(reach[k].begin(), reach[k].end(), [](int a, int b) { const double x = level_(a), y = level_(b); return x != y ? x < y : strcmp(all[a].name, all[b].name) < 0; });
        for (int x : reach[k]) t.coal += level_(x) * sizeOf_(x); t.boxes = (int)reach[k].size();
        for (auto& p : pumps) if (hypot(p[0] - t.at[0], p[1] - t.at[2]) <= WATER_REACH) t.water = true;
        const bool fuel = t.coal > 1e-6 || h.hopper > 1e-6, fire = t.missing.empty() && fuel && !h.stop;
        h.heat = std::min(1.0, std::max(0.0, h.heat + (fire ? sec / 120 : -sec / 90)));
        t.mw = t.missing.empty() && fuel ? h.heat * STEAM_MW * (t.water ? 1 : 0.5) : 0;
        if (!t.missing.empty()) { if (t.gen) say("Power station: still to bolt: " + t.missing); }
        else if (!fuel) say("Power station: no fuel. Fill a fuel bunker, set a coal box on a bay, or bring oil to a burner");
        else if (!h.stop && !t.water) say("Power station: half power. Needs a running pump station within 80 m");
    }
}
// after it: the coal that went, and the boxes under a loader
static double FromPresses(const double* at, double want);
static void Burn(int n, double sec) {
    for (auto it = gone.begin(); it != gone.end();) { bool here = false; for (int x = 0; x < n; x++) here |= it->first == all[x].name; if (here) ++it; else { coal.erase(it->first); it = gone.erase(it); } }
    for (size_t k = 0; k < stations.size(); k++) {
        Station& t = stations[k]; Heat& h = heats[t.name];
        if (t.missing.empty() && !h.stop) {                    // what came from a bunker first, then the boxes
            double eat = std::max(1.0, t.load) * sec / 60; const double some = std::min(eat, h.hopper); h.hopper -= some; eat = (eat - some) / BOX_MWMIN;
            for (int x : reach[k]) {
                const double l = level_(x), z = sizeOf_(x), d = std::min(l * z, eat); if (d > 0) coal[all[x].name] = l - d / z; eat -= d;
                if (z < 1 && l - d / z < 0.003 && !gone.count(all[x].name)) { gone[all[x].name] = 1; coal[all[x].name] = 0; Ask a = { 0, 8, 0, 0 }; a.text = all[x].name; AcquireSRWLockExclusive(&askLock); put(all[x].name, 900, a); ReleaseSRWLockExclusive(&askLock); }      // the pallet burns with its wood
                if (eat <= 0) break;
            }
        }
        t.minutes = (t.coal * BOX_MWMIN + h.hopper + t.pile) / std::max(1.0, t.load);
    }
    filling.clear();
    for (const Node& q : nodes) if (q.user && !strcmp(q.user->id, "stl_load") && q.on && q.paid) for (int i = 0; i < n; i++) {
        if (all[i].moving || strcmp(all[i].id, "stl_fuel")) continue;
        double l[3]; Local(q.at, q.yaw, all[i].at, l);
        if (fabs(l[0]) > 1.6 || fabs(l[2]) > 2.5 || l[1] < -1.5 || l[1] > 3) continue;
        const double v = level_(i); double d = std::min(1 - v, sec / 90); if (d <= 0) continue;
        const double got = FromPresses(q.at, d); if (got < d && !buyCoal) d = got; if (d <= 0) { say("Coal loader: no coal. Build a coal press within 30 m, or bring it gravel and oil"); continue; }
        coal[all[i].name] = v + d; filling.push_back(all[i].name); bill += std::max(0.0, d - got) * COAL_PRICE;
    }
}
static void Ends(const Node& q, double out[3][3]) {        // left, top, right
    static const double T[3][3] = { { -6.7, 0.35, 0 }, { 0, 3.19, 0 }, { 6.7, 0.35, 0 } }, P[3][3] = { { -1.4, 11.40, 0 }, { 0, 11.53, 0 }, { 1.4, 11.40, 0 } }, M[3][3] = { { -1.8, 14.12, 0 }, { 0, 16.08, 0 }, { 1.8, 14.12, 0 } };
    for (int k = 0; k < 3; k++) SB_World(q.at, q.yaw, q.volt == 2 ? T[k] : q.volt ? M[k] : P[k], out[k]);
}
// a transformer and what may stand on each side of it: on the high side a gantry the line lands on, on the low side the cabinets it leaves from
struct Step { Kind kind, high, low; int hv, lvs; double hx, hy, lx, ly, dz, carry, more; const char* name; const char* hp; const char* lp; };
static const Step STEPS[2] = { { K_TRAFO, K_BUSBAR, K_SWGEAR, 2, 3, 0.75, 4.1, -0.75, 3.5, 1.5, 20, 10, "Power transformer", "tower", "medium or wooden pole" },
    { K_MTRAFO, K_MFRAME, K_LPANEL, 1, 1, 0.5, 2.95, -0.5, 2.5, 0.8, 6, 3, "Medium transformer", "medium pole", "wooden pole" } };
static const struct { Kind k; double x, y, z; } DEVS[] = { { K_BUSBAR, 2.0, 5.2, 1.2 }, { K_SWGEAR, 1.2, 2.72, 0.4 }, { K_MFRAME, 1.2, 5.0, 0.55 }, { K_LPANEL, 0.7, 2.25, 0.25 } };
static bool yardKind(Kind k) { return k == K_LINE || k == K_TRAFO || k == K_MTRAFO || k == K_BUSBAR || k == K_SWGEAR || k == K_MFRAME || k == K_LPANEL; }
static double lineSells; static int officeVolt = -1;           // what the office's line can sell, and its class
struct Flow { double green, steam, gen, want; };
static double GateCount(); static double PlanCount(); static double SurveyCount(); static double steelOf(); static double partsOf();
static bool conveyor(const Node& q) { return q.user && (!strcmp(q.user->id, "stl_belt") || !strcmp(q.user->id, "stl_incline") || !strcmp(q.user->id, "stl_cv12") || !strcmp(q.user->id, "stl_cv6") || !strcmp(q.user->id, "stl_cv24") || !strcmp(q.user->id, "stl_cvr") || !strcmp(q.user->id, "stl_sort") || !strcmp(q.user->id, "stl_sell")); }
static void Share() {
    const int n = (int)nodes.size(); Totals t = {}; lineSells = 0; officeVolt = -1;
    std::vector<int> net(n); for (int i = 0; i < n; i++) net[i] = i;
    // the lines: each class only to its own, the shortest first, no loops, three at a pole at most
    std::vector<Edge> e;
    for (int a = 0; a < n; a++) if (nodes[a].kind == K_LINE) for (int b = a + 1; b < n; b++) if (nodes[b].kind == K_LINE && nodes[a].volt == nodes[b].volt) {
        const double d = flat(nodes[a].at, nodes[b].at); if (d > 1 && d <= SPAN[nodes[a].volt]) e.push_back({ a, b, d });
    }
    auto shorter = [](const Edge& a, const Edge& b) { return a.d < b.d; };
    std::stable_sort(e.begin(), e.end(), shorter);
    for (const Edge& q : e) {
        const int a = find(net, q.a), b = find(net, q.b);
        if (a == b || nodes[q.a].links >= 3 || nodes[q.b].links >= 3) continue;
        net[a] = b; nodes[q.a].links++; nodes[q.b].links++; lines.push_back(q);
    }
    // solar tables side by side are wired to each other; a line of conveyors carries its own cable along
    std::vector<Edge> r;
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) {
        const bool sun = nodes[a].kind == K_SOLAR && nodes[b].kind == K_SOLAR, stackA = stacks(nodes[a].user), stackB = stacks(nodes[b].user), belt = (conveyor(nodes[a]) && (conveyor(nodes[b]) || stackB)) || (stackA && conveyor(nodes[b])), lamps = light(nodes[a]) && nodes[a].user == nodes[b].user && !strcmp(nodes[a].user->id, "stl_lamp");
        const double d = sun || belt || lamps ? flat(nodes[a].at, nodes[b].at) : 1e9; if (d <= (lamps ? LAMPS : belt && (stackA || stackB) ? 20 : belt ? 18 : ROW)) r.push_back({ a, b, d });
    }
    std::stable_sort(r.begin(), r.end(), shorter);
    for (const Edge& q : r) {
        const int a = find(net, q.a), b = find(net, q.b); const bool sun = nodes[q.a].kind == K_SOLAR || light(nodes[q.a]);
        if (a == b || (sun && (nodes[q.a].links >= 3 || nodes[q.b].links >= 3))) continue;
        net[a] = b; nodes[q.a].links++; nodes[q.b].links++; if (sun) rows.push_back(q);
    }
    std::vector<bool> served(n); std::vector<int> row(n); for (int i = 0; i < n; i++) row[i] = find(net, i);

    // ---- the cables. A pole has room for twelve: a machine takes one or three
    auto place = [&](const Node& q, double x, double y, double z, double* o) { const double p[3] = { x, y, z }; SB_World(q.at, q.yaw, p, o); };
    auto hang = [&](Cable c) {                                 // three side by side: the order in which none cross
        if (c.phases == 3) { double u = 0, v = 0; for (int k = 0; k < 3; k++) u += flat(c.a[k], c.b[k]), v += flat(c.a[k], c.b[2 - k]); if (v < u) for (int j = 0; j < 3; j++) std::swap(c.b[0][j], c.b[2][j]); }
        nodes[c.pole].drops += c.phases; drops.push_back(c);
    };
    auto fromPole = [&](const Node& p, const double* to, double o[3][3]) {
        if (p.volt != 2) { Ends(p, o); return; }
        double l[3], q[3]; place(p, -5, 0, 0, l); place(p, 5, 0, 0, q); const double g = flat(l, to) < flat(q, to) ? -1 : 1;     // the end of the arm nearer to it
        place(p, g * 3.5, 0.35, 0, o[0]); place(p, g * 5.1, 0.35, 0, o[1]); place(p, g * 6.7, 0.35, 0, o[2]);
    };
    auto fromDev = [&](const Node& d, const double* to, double o[3][3]) {      // the terminals on the side that looks at it
        for (auto& v : DEVS) if (v.k == d.kind) { double l[3], q[3]; place(d, 0, 0, -v.z, l); place(d, 0, 0, v.z, q); const double g = flat(l, to) < flat(q, to) ? -1 : 1; for (int k = 0; k < 3; k++) place(d, v.x * (k - 1), v.y, g * v.z, o[k]); }
    };
    auto pole = [&](const double* at, int volt, int room) {
        int best = -1; double d = 1e9; for (int i = 0; i < n; i++) if (nodes[i].kind == K_LINE && nodes[i].volt == volt && nodes[i].drops + room <= 12) { const double x = flat(nodes[i].at, at); if (x <= reachOf(nodes[i]) && x < d) d = x, best = i; } return best; };
    auto device = [&](const Node& q, Kind k) { int best = -1; double d = YARD; for (int i = 0; i < n; i++) if (nodes[i].kind == k) { const double x = flat(nodes[i].at, q.at); if (x <= d) d = x, best = i; } return best; };
    struct Join { int a, b; double carry; }; std::vector<Join> joins; std::vector<int> fed(n, -1);
    for (const Step& st : STEPS) for (int i = 0; i < n; i++) if (nodes[i].kind == st.kind) {
        Node& T = nodes[i]; int got[2] = { -1, -1 }; double carry = st.carry;
        for (int side = 0; side < 2; side++) {                 // 0 high, 1 low
            const int dev = device(T, side ? st.low : st.high); int p = -1; bool through = false;
            double end[3][3]; for (int k = 0; k < 3; k++) place(T, side ? st.lx : st.hx, side ? st.ly : st.hy, st.dz * (k - 1), end[k]);
            double far_ = 1e9;                                 // the nearest line it may take: that is the one meant for it
            for (int v = 2; v >= 0; v--) {
                if (side ? !(st.lvs >> v & 1) || v >= st.hv : v != st.hv) continue;
                int q = -1; bool by = false;
                if (dev >= 0) { q = fed[dev] >= 0 ? (nodes[fed[dev]].volt == v && nodes[fed[dev]].drops + 3 <= 12 ? fed[dev] : -1) : pole(nodes[dev].at, v, 6); by = q >= 0; }
                if (q < 0) q = pole(T.at, v, 3);
                if (q < 0) continue;
                const double x = flat(nodes[q].at, by ? nodes[dev].at : T.at) + (by ? 0 : 1000); if (x < far_) far_ = x, p = q, through = by;
            }
            if (p < 0) continue;
            got[side] = p; Cable c = {}; c.pole = p; c.phases = 3;
            if (through) {
                const Node& D = nodes[dev];
                if (fed[dev] < 0) { Cable f = c; f.to = dev; f.sag = 0.02 * flat(nodes[p].at, D.at); fromPole(nodes[p], D.at, f.a); fromDev(D, nodes[p].at, f.b); hang(f); fed[dev] = p; nodes[dev].wired = true; net[find(net, dev)] = find(net, p); }
                fromDev(D, T.at, c.a); c.sag = 0.015 * flat(D.at, T.at); carry += st.more;
            } else { fromPole(nodes[p], T.at, c.a); c.sag = 0.02 * flat(nodes[p].at, T.at); }
            c.to = i; memcpy(c.b, end, sizeof end); hang(c);
        }
        T.wired = got[0] >= 0 && got[1] >= 0;
        if (got[0] < 0) say(std::string(st.name) + ": no " + st.hp + " within 40 m of its high side");
        if (got[1] < 0) say(std::string(st.name) + ": no " + st.lp + " within 40 m of its low side");
        if (T.wired) { T.cap = carry; joins.push_back({ got[0], got[1], carry }); }
    }
    for (int i = 0; i < n; i++) if (!nodes[i].wired) for (const Step& st : STEPS) {
        if (nodes[i].kind == st.high) say(std::string(st.high == K_BUSBAR ? "Busbar gantry" : "Medium line gantry") + ": needs its transformer within 25 m and a " + st.hp + " within 40 m");
        if (nodes[i].kind == st.low) say(std::string(st.low == K_SWGEAR ? "Switchgear" : "Low voltage cabinets") + ": needs its transformer within 25 m and a " + st.lp + " within 40 m");
    }
    // the office takes the biggest line it can reach, one with a span if there is one
    int office = -1, officePole = -1;
    for (int i = 0; i < n; i++) if (nodes[i].kind == K_OFFICE) {
        int p = -1; for (int span = 1; span >= 0 && p < 0; span--) for (int v = 2; v >= 0 && p < 0; v--) { const int q = pole(nodes[i].at, v, 3); if (q >= 0 && nodes[q].links >= span) p = q; }
        if (p < 0) continue;
        Cable c = {}; c.pole = p; c.phases = nodes[p].volt ? 3 : 1; c.to = i; c.sag = 0.025 * flat(nodes[p].at, nodes[i].at);
        fromPole(nodes[p], nodes[i].at, c.a); for (int k = 0; k < 3; k++) place(nodes[i], 2.56, c.phases == 3 ? 5.2 + 0.5 * k : 6.3, 0, c.b[k]);
        hang(c); net[find(net, i)] = find(net, p); nodes[i].wired = true;
        const double sells = nodes[p].links || !nodes[p].volt ? CARRY[nodes[p].volt] : CARRY[0];
        if (office < 0 || sells > lineSells) { office = i; officePole = p; lineSells = sells; officeVolt = nodes[p].volt; }
    }
    // every machine takes a cable of its own from a line of its class: the nearest with room, one for each machine or row
    std::vector<Edge> w;
    for (int p = 0; p < n; p++) if (nodes[p].kind == K_LINE) for (int i = 0; i < n; i++) if (!yardKind(nodes[i].kind) && nodes[i].kind != K_OFFICE && voltOf(nodes[i]) == nodes[p].volt) { const double d = flat(nodes[p].at, nodes[i].at); if (d <= reachOf(nodes[p])) w.push_back({ p, i, d }); }
    std::stable_sort(w.begin(), w.end(), shorter);
    for (const Edge& q : w) {
        Node& m = nodes[q.b]; const Node& p = nodes[q.a]; const int room = p.volt ? 3 : 1;
        if (served[row[q.b]] || p.drops + room > 12) continue;
        served[row[q.b]] = true; net[find(net, q.b)] = find(net, q.a);
        Cable c = {}; c.pole = q.a; c.phases = room; c.to = q.b; c.sag = (room == 3 ? 0.02 : 0.025) * q.d;
        if (room == 3) fromPole(p, m.at, c.a);
        else { double l[3], o[3]; place(p, -0.9, 10.93, 0, l); place(p, 0.9, 10.93, 0, o); memcpy(c.a[0], flat(l, m.wire) < flat(o, m.wire) ? l : o, sizeof l); }
        if (m.kind == K_WIND && m.tx) for (int k = 0; k < 3; k++) { const double t_[3] = { 0, 2.34, 0.42 * (k - 1) }; SB_World(m.txAt, m.txYaw, t_, c.b[k]); }
        else if (m.kind == K_WIND) { const double ux = (p.at[0] - m.at[0]) / std::max(0.1, q.d), uz = (p.at[2] - m.at[2]) / std::max(0.1, q.d); for (int k = 0; k < 3; k++) { c.b[k][0] = m.wire[0] + ux - uz * 0.2 * (k - 1); c.b[k][1] = m.wire[1]; c.b[k][2] = m.wire[2] + uz + ux * 0.2 * (k - 1); } }      // no transformer yet: they go into the tower
        else if (m.kind == K_HYDRO) for (int k = 0; k < 3; k++) place(m, 0.5 * (k - 1), 2.2, 2.25, c.b[k]);
        else if (m.kind == K_STEAM) for (int k = 0; k < 3; k++) place(m, 1.5, 3.6, 0.7 * (k - 1), c.b[k]);
        else memcpy(c.b[0], m.wire, sizeof c.b[0]);
        hang(c);
    }
    for (int i = 0; i < n; i++) if (nodes[i].kind == K_LINE) nodes[i].wired = true; else if (!yardKind(nodes[i].kind) && nodes[i].kind != K_OFFICE) nodes[i].wired = served[row[i]];

    // ---- what each plant can make
    std::vector<int> in; for (int i = 0; i < (int)hostOf.size(); i++) if (!all[i].moving && !strcmp(all[i].id, "stl_hyd_in")) in.push_back(i);
    std::vector<bool> used(in.size());
    const double wind = Wind();
    std::vector<std::pair<Node*, int>> feeds;      // a turbine and its intake
    for (Node& q : nodes) {
        if (q.kind == K_WIND) q.mw = WIND_MW * wind;
        if (q.kind == K_SOLAR) q.mw = SOLAR_MW;
        if (q.kind == K_GENSET) q.mw = GENSET_MW;
        if (q.kind == K_OTHER) q.mw = q.gen->makes * shareOf(q.name, q.gen);
        if (q.kind == K_WHEEL) { auto w = hostOf[q.i] >= 0 ? wheelDepth.find(all[hostOf[q.i]].name) : wheelDepth.end(); q.flow = anyWater || (!isHost && !shared) ? 1 : w == wheelDepth.end() || w->second < 0.05 ? 0 : std::min(1.0, w->second / WHEEL_DEEP); q.mw = WHEEL_MW * q.flow; if (w != wheelDepth.end() && !anyWater && w->second < 0.05) say("Water wheel: it hangs dry. Set the blue edge of its base over the water"); }
        if (q.kind == K_STEAM) q.mw = q.station >= 0 ? stations[q.station].mw : 0;
        if (q.kind != K_HYDRO) continue;
        int best = -1; double drop = 0.5, flow_ = 1, far_ = 1e9; bool near_ = false, dry = false;
        for (size_t k = 0; k < in.size(); k++) if (!used[k] && flat(all[in[k]].at, q.at) <= INTAKE_REACH) {
            near_ = true; auto w = intakes.find(all[in[k]].name); const bool real = w != intakes.end() && w->second.known && !anyWater;
            if (real && w->second.depth < 0.08) { dry = true; continue; }
            const double h = (real ? std::max(w->second.level, all[in[k]].at[1] - 1) : all[in[k]].at[1]) - q.at[1]; const double d = flat(all[in[k]].at, q.at); if (h > 0.5 && (h > drop + 0.5 || (h > drop - 0.5 && d < far_))) drop = h, far_ = d, best = (int)k, flow_ = real ? std::min(1.0, w->second.depth / 0.8) : 1;      // the highest water; of two alike, the nearer
        }
        q.drop = best >= 0 ? drop : 0; q.flow = flow_;
        for (auto& w : intakes) if (w.second.turbine == all[q.i].name) w.second.turbine.clear();
        if (best >= 0) {
            used[best] = true; q.mw = std::min(HYDRO_MW, HYDRO_PER_M * drop) * flow_;
            Intake& w = intakes[all[in[best]].name]; w.turbine = all[q.i].name; w.drop = drop; feeds.push_back({ &q, in[best] });
        }
        else say(dry ? "Hydro turbine: its river intake stands dry. Set the rack in the water" : near_ ? "Hydro turbine: the water must stand higher than it" : "Hydro turbine: no free river intake within 80 m");
    }
    // pipes that cross are changed over: the shorter way for both of them. Each turbine then has the drop and the water of its own intake
    auto gives = [&](const Node& q, int k, double* drop, double* flow_) { auto w = intakes.find(all[k].name); const bool real = w != intakes.end() && w->second.known && !anyWater; if (real && w->second.depth < 0.08) return false; *drop = (real ? std::max(w->second.level, all[k].at[1] - 1) : all[k].at[1]) - q.at[1]; *flow_ = real ? std::min(1.0, w->second.depth / 0.8) : 1; return *drop > 0.5 && flat(all[k].at, q.at) <= INTAKE_REACH; };
    for (int round = 0, more = 1; more && round < 12; round++) { more = 0; for (size_t a = 0; a < feeds.size(); a++) for (size_t b = a + 1; b < feeds.size(); b++) { double d, f; if (flat(all[feeds[a].second].at, feeds[a].first->at) + flat(all[feeds[b].second].at, feeds[b].first->at) <= flat(all[feeds[b].second].at, feeds[a].first->at) + flat(all[feeds[a].second].at, feeds[b].first->at) + 0.3) continue; if (!gives(*feeds[a].first, feeds[b].second, &d, &f) || !gives(*feeds[b].first, feeds[a].second, &d, &f)) continue; std::swap(feeds[a].second, feeds[b].second); more = 1; } }
    for (auto& e : feeds) { Node& q = *e.first; double d, f; if (!gives(q, e.second, &d, &f)) continue; q.drop = d; q.flow = f; q.mw = std::min(HYDRO_MW, HYDRO_PER_M * d) * f; Intake& w = intakes[all[e.second].name]; w.turbine = all[q.i].name; const SBPlaced& b = all[e.second]; PenWay y;
        const double top[3] = { 1.1, 1.9, -1.1 }, out_[3] = { 1.1, 1.9, -3.0 }, mouth[3] = { 1.1, 1.25, -3.1 }, in_[3] = { 1.1, 1.25, -6.0 }; double o[3]; SB_World(b.at, b.yaw, top, y.from); SB_World(b.at, b.yaw, out_, o); y.top[0] = o[0]; y.top[1] = o[2]; SB_World(q.at, q.yaw, mouth, y.to); SB_World(q.at, q.yaw, in_, y.in);
        if (memcmp(&y, &w.way, sizeof y)) w.way = y, w.ground.clear(), w.wait_ = 0; }
    // ---- the grids of one class, and all that hang together through transformers
    std::vector<int> grid(n), whole(n); for (int i = 0; i < n; i++) grid[i] = find(net, i), whole[i] = i;
    for (int i = 0; i < n; i++) whole[find(whole, i)] = find(whole, grid[i]);
    for (const Join& j : joins) whole[find(whole, j.a)] = find(whole, j.b);
    for (int i = 0; i < n; i++) if (nodes[i].wired && (nodes[i].kind == K_TRAFO || nodes[i].kind == K_MTRAFO)) for (auto& c : drops) if (c.to == i) { whole[find(whole, i)] = find(whole, c.pole); break; }
    std::vector<Flow> flow(n, Flow{ 0, 0, 0, 0 });
    for (int i = 0; i < n; i++) if (nodes[i].wired) { Node& q = nodes[i]; Flow& f = flow[grid[i]]; if (q.kind == K_WIND || q.kind == K_SOLAR || q.kind == K_HYDRO || q.kind == K_WHEEL || q.kind == K_OTHER) f.green += q.mw; if (q.kind == K_STEAM) f.steam += q.mw; if (q.kind == K_GENSET) f.gen += q.mw; }
    const int home = office >= 0 ? find(whole, office) : -1;
    {   // the high towers under voltage: something on their net makes power, or it hangs together with the office. They hum, and their insulators glow
        std::map<int, double> made; for (int i = 0; i < n; i++) if (grid[i] == i) made[find(whole, i)] += flow[i].green + flow[i].steam + flow[i].gen; hvLive.clear();
        for (int i = 0; i < n; i++) if (nodes[i].kind == K_LINE && nodes[i].volt == 2 && nodes[i].links > 0 && (made[find(whole, i)] > 0.01 || (home >= 0 && find(whole, i) == home))) hvLive.push_back({ nodes[i].at[0], nodes[i].at[1], nodes[i].at[2] }); }
    for (int i = 0; i < n; i++) {
        Node& q = nodes[i]; const bool here = home >= 0 && find(whole, i) == home; q.paid = here && q.wired; if (q.kind == K_OFFICE) t.offices++;
        const Kind k = q.kind; const char* what = k == K_WIND ? "Wind turbine" : k == K_SOLAR ? "Solar table" : k == K_HYDRO ? "Hydro turbine" : k == K_WHEEL ? "Water wheel" : k == K_GENSET ? "Generator" : k == K_STEAM ? "Power station" : k == K_USER ? q.user->what : k == K_OTHER ? q.gen->what : 0;
        if (k == K_OFFICE && !q.wired) say("Grid office: no line within 40 m");
        if (what && !q.wired && k == K_USER && !strcmp(q.user->id, "stl_mast")) ;      // a mast may stand for looks
        else if (what && !q.wired) { bool full = false; for (auto& p : nodes) full |= p.kind == K_LINE && p.volt == voltOf(q) && flat(p.at, q.at) <= reachOf(p); say(std::string(what) + (full ? ": the pole near it is full. Set one more" : std::string(": no cable. Set ") + LINE[voltOf(q)] + " within 40 m")); if (q.user) t.idle++; }
        else if (what && !here && k != K_USER) say(std::string(what) + ": its line does not reach the grid office");
        if (here && q.wired) { if (k == K_WIND) t.wind += q.mw; if (k == K_SOLAR) t.solar += q.mw; if (k == K_HYDRO || k == K_WHEEL) t.hydro += q.mw; if (k == K_OTHER) t.other += q.mw; }
        if (q.user && q.wired) { t.wanted += needs(q); if (here) { q.on = true; t.perMin += q.user->pay * (q.user->sound ? shareOf(q.name, q.user) : 1); t.used += needs(q); flow[grid[i]].want += needs(q); } }
    }
    starved.clear();
    // off the grid: plant runs on what its own lines make, earns nothing and costs nothing
    for (int root = 0; root < n; root++) if (find(whole, root) == root && root != home) {
        double left = 0, steam = 0, spent = 0; for (int i = 0; i < n; i++) if (grid[i] == i && find(whole, i) == root) left += flow[i].green + flow[i].steam + flow[i].gen, steam += flow[i].steam;
        const double green = left - steam;
        std::vector<int> mine_; for (int i = 0; i < n; i++) if (nodes[i].user && nodes[i].wired && find(whole, i) == root) mine_.push_back(i);
        std::stable_sort(mine_.begin(), mine_.end(), [&](int a, int b) { return needs(nodes[a]) < needs(nodes[b]); });      // the small ones first: more of them run
        for (int i : mine_) {
            const std::string what = nodes[i].user->what;
            if (needs(nodes[i]) > left + 1e-9) { starved[nodes[i].name] = needs(nodes[i]); char b_[80]; snprintf(b_, sizeof b_, ": not enough power on its line. It needs %.3g MW", needs(nodes[i])); say(what + b_); t.idle++; continue; }
            left -= needs(nodes[i]); spent += needs(nodes[i]); nodes[i].on = true; say(what + ": runs, but its line does not reach the grid office");
        }
        if (steam > 0) for (int i = 0; i < n; i++) if (nodes[i].kind == K_STEAM && nodes[i].station >= 0 && nodes[i].wired && find(whole, i) == root) stations[nodes[i].station].load = std::min(steam, std::max(0.0, spent - green)) * nodes[i].mw / steam;
    }
    // on the grid: from the far ends to the office, through each transformer no more than it carries
    if (home >= 0) {
        double steamUsed = 0, held = 0, steamAll = 0; std::vector<int> from(n, -2), order; const int root = grid[officePole]; from[root] = -1; order.push_back(root);
        std::vector<double> carry(n);
        for (size_t k = 0; k < order.size(); k++) for (const Join& j : joins) for (int way = 0; way < 2; way++) {
            const int a = grid[way ? j.b : j.a], b = grid[way ? j.a : j.b]; if (a != order[k]) continue;
            if (from[b] == -2) from[b] = a, order.push_back(b);
            if (from[b] == a) carry[b] += j.carry;             // several side by side add up
        }
        for (int g : order) steamAll += flow[g].steam;
        for (size_t k = order.size(); k-- > 0;) {
            Flow& f = flow[order[k]];
            const double own = std::min(f.want, f.green); f.want -= own; f.green -= own;
            const double hot = std::min(f.want, f.steam); f.want -= hot; f.steam -= hot; steamUsed += hot;
            if (from[order[k]] < 0) break;
            const double most = carry[order[k]], g2 = std::min(f.green, most), s2 = std::min(f.steam, most - g2); held += f.green - g2 + f.steam - s2;
            Flow& up = flow[from[order[k]]]; up.green += g2; up.steam += s2; up.gen += f.gen; up.want += f.want;
        }
        Flow& f = flow[root];
        const double gen = std::min(f.gen, f.want), grid_ = f.want - gen, g3 = std::min(f.green, lineSells), s3 = std::min(f.steam, lineSells - g3);
        steamUsed += s3; t.sold = g3 + s3; t.genset = gen; t.bought = grid_; t.steam = steamUsed;
        t.perMin += t.sold * SELL - gen * FUEL - grid_ * BUY;
        if (steamAll > 0) for (Node& q : nodes) if (q.kind == K_STEAM && q.paid && q.station >= 0) stations[q.station].load = std::min(q.mw, steamUsed * q.mw / steamAll);
        char b[112];
        if (held > 1) { snprintf(b, sizeof b, "A transformer is full: %.0f MW held back. Complete its foundation, or hang the office on a bigger line", held); say(b); }
        const double over = f.green - g3 + f.steam - s3;
        if (over > 0.5) { snprintf(b, sizeof b, officeVolt < 2 ? "%.0f MW cannot be sold: the office hangs on a %s line, %.0f MW at most" : "%.0f MW cannot be sold: the %s line is full at %.0f MW", over, officeVolt == 2 ? "tower" : officeVolt ? "medium" : "wooden", lineSells); say(b); }
    }
    now_ = t;
}

// ---- contracts: seven clients, each with one job open at a time. A job pays once, and is kept with the office. Never change the order
// of this list: saves hold the numbers. What is counted: an id: bolted up; '@': running on power; '~': wired to the office; '#': below
struct Part { const char* what; int need; const char* count; };
struct Contract { const char* name; int pay; Part part[3]; };
static const Contract CONTRACTS[] = {
    /* 0*/ { "Raise the steel", 5000, { { "roof trusses", 1, "stl_truss" } } },
    /* 1*/ { "Close in a building", 15000, { { "trusses", 2, "stl_truss" }, { "roof panels", 2, "stl_roof" }, { "side wall sheets", 6, "stl_wall_side" } } },
    /* 2*/ { "Bridge the gap", 12000, { { "girders", 2, "#girders" }, { "deck slabs", 4, "#slabs" } } },
    /* 3*/ { "Cross the river", 30000, { { "24 m truss girders", 2, "stl_girder_t" }, { "deck slabs", 8, "#slabs" } } },
    /* 4*/ { "String a line", 6000, { { "spans between poles", 3, "#low" } } },
    /* 5*/ { "First power sold", 6000, { { "MW sold", 1, "#sold" } } },
    /* 6*/ { "Build a switchyard", 25000, { { "transformer, both sides wired", 1, "#yard" }, { "switchgear", 1, "~g" }, { "busbar", 1, "~b" } } },
    /* 7*/ { "Solar field", 12000, { { "wired solar tables", 6, "~s" } } },
    /* 8*/ { "Tame the river", 25000, { { "MW of wired hydro", 4, "#hydro" } } },
    /* 9*/ { "Wind farm", 35000, { { "wired wind turbines", 3, "~w" } } },
    /*10*/ { "Water supply", 12000, { { "water tank", 1, "stl_tank" }, { "running pump", 1, "@stl_pump" } } },
    /*11*/ { "Crushing plant", 35000, { { "running crusher", 1, "@stl_crusher" }, { "running screen", 1, "@stl_screen" }, { "surge bin", 1, "stl_bin" } } },
    /*12*/ { "Haul by belt", 15000, { { "running conveyors", 4, "#belts" } } },
    /*13*/ { "Working shaft", 35000, { { "mine shaft with its hoist deck", 1, "stl_sheave" }, { "running winder", 1, "@stl_winder" } } },
    /*14*/ { "Twenty megawatts", 60000, { { "MW sold", 20, "#sold" } } },
    /*15*/ { "Workshop", 40000, { { "trusses", 4, "stl_truss" }, { "roof panels", 6, "stl_roof" }, { "side wall sheets", 18, "stl_wall_side" } } },
    /*16*/ { "Haul truck shed", 80000, { { "trusses", 6, "stl_truss" }, { "roof panels", 10, "stl_roof" }, { "side wall sheets", 30, "stl_wall_side" } } },
    /*17*/ { "Safe crossing", 20000, { { "girders", 4, "#girders" }, { "deck slabs", 8, "#slabs" }, { "guard rails", 4, "#rails" } } },
    /*18*/ { "Long crossing", 90000, { { "24 m truss girders", 8, "stl_girder_t" }, { "deck slabs", 16, "#slabs" }, { "side arches", 4, "stl_bowarch" } } },
    /*19*/ { "High line", 25000, { { "spans between towers", 3, "#high" } } },
    /*20*/ { "Standby power", 12000, { { "wired generators", 2, "~n" } } },
    /*21*/ { "Solar park", 40000, { { "wired solar tables", 20, "~s" } } },
    /*22*/ { "Big wind", 100000, { { "wired wind turbines", 8, "~w" } } },
    /*23*/ { "Forty megawatts", 120000, { { "MW sold", 40, "#sold" } } },
    /*24*/ { "Fire water", 25000, { { "water tanks", 2, "stl_tank" }, { "running pumps", 2, "@stl_pump" } } },
    /*25*/ { "Drain the road", 8000, { { "culvert pipes", 6, "stl_culvert" } } },
    /*26*/ { "Hold the bank", 8000, { { "retaining walls", 6, "stl_rwall" } } },
    /*27*/ { "Long belt", 40000, { { "running conveyors", 12, "#belts" } } },
    /*28*/ { "Second crushing line", 80000, { { "running crushers", 2, "@stl_crusher" }, { "running screens", 2, "@stl_screen" }, { "surge bins", 2, "stl_bin" } } },
    /*29*/ { "Truck dump", 10000, { { "haul truck tip", 1, "stl_dump" }, { "inclined conveyor", 1, "stl_incline" } } },
    /*30*/ { "Light the yard", 8000, { { "light masts", 4, "stl_mast" }, { "fuel tank", 1, "stl_ftank" }, { "wash arch", 1, "stl_arch" } } },
    /*31*/ { "Scaffold job", 8000, { { "scaffold lifts", 6, "stl_scaf" }, { "scaffold stairs", 2, "stl_scaf_stair" } } },
    /*32*/ { "Raise the stack", 20000, { { "station stack, 24 m", 1, "stl_tp_st3" } } },
    /*33*/ { "First steam", 75000, { { "MW of steam power", 10, "#steam" } } },
    /*34*/ { "Stock the bays", 15000, { { "full coal boxes on fuel bays", 3, "#coal" } } },
    /*35*/ { "Base load", 150000, { { "MW of steam power", 40, "#steam" } } },
    /*36*/ { "Medium line", 15000, { { "spans between medium poles", 3, "#mid" }, { "wired medium transformer", 1, "~m" } } },
    /*37*/ { "Burn what you dig", 30000, { { "fuel bunkers feeding a station", 1, "#bunker" }, { "MW of steam power", 10, "#steam" } } },
    /*38*/ { "Clear the timber", 25000, { { "logs cut up", 5, "#logs" } } },
    /*39*/ { "Move the mountain", 40000, { { "m3 laid by stackers", 60, "#gravel" } } },
    /*40*/ { "Light the road", 20000, { { "street lights on", 6, "#lights" } } },
    /*41*/ { "Strike oil", 30000, { { "wells pumping", 1, "#wells" } } },
    /*42*/ { "Lay a pipeline", 20000, { { "pipe sections", 10, "#pipes" }, { "oil tank", 1, "stl_otank" } } },
    /*43*/ { "First tanker", 25000, { { "m3 trucked to a depot", 20, "#trucked" } } },
    /*44*/ { "Refine it", 50000, { { "m3 of fuel made", 50, "#fuel" } } },
    /*45*/ { "Oil fired", 60000, { { "MW of steam from oil", 10, "#oilmw" } } },
    /*46*/ { "Oil field", 120000, { { "wells pumping", 5, "#wells" }, { "m3 of oil sold", 500, "#oilsold" } } },
    /*47*/ { "Make your own coal", 60000, { { "boxes of coal pressed", 3, "#tpress" } } },
};
static const int NCON = sizeof CONTRACTS / sizeof *CONTRACTS;
struct Client { const char* name; int jobs[14]; };              // in the order they are given out, -1 ends
static const Client CLIENTS[] = {
    { "Builders", { 0, 1, 15, 16, -1 } }, { "Roads and bridges", { 2, 17, 3, 18, -1 } }, { "Grid company", { 4, 5, 36, 19, 6, 14, 23, -1 } },
    { "Green energy", { 7, 8, 9, 20, 21, 22, -1 } }, { "Town works", { 25, 40, 38, 26, 10, 30, 31, 24, -1 } }, { "Mining company", { 12, 29, 11, 39, 13, 27, 28, -1 } }, { "Power station", { 32, 33, 34, 37, 47, 35, -1 } }, { "Oil company", { 41, 42, 43, 44, 45, 46, -1 } } };
static double OilCount(const char* w);
static double frameUp() { double k = 0; for (auto& b : built) if (!strncmp(b.first.c_str(), "stl_m_", 6) && !frameSlab(b.first.c_str()) && b.first != "stl_m_plate") k += b.second; return k; }
static double have(const char* w) {
    auto b = [](const char* id) { auto it = built.find(id); return it == built.end() ? 0.0 : (double)it->second; };
    if (*w == '@') return powered(w + 1);
    if (*w == '~') { const Kind k = w[1] == 's' ? K_SOLAR : w[1] == 'w' ? K_WIND : w[1] == 'n' ? K_GENSET : w[1] == 'g' ? K_SWGEAR : w[1] == 'm' ? K_MTRAFO : w[1] == 'h' ? K_WHEEL : K_BUSBAR; int m = 0; for (auto& q : nodes) m += q.kind == k && q.paid; return m; }
    if (*w != '#') return b(w);
    if (!strcmp(w, "#girders")) return b("stl_girder") + b("stl_girder_s") + b("stl_girder_t");
    if (!strcmp(w, "#slabs")) return b("stl_slab") + b("stl_slab2");
    if (!strcmp(w, "#rails")) return b("stl_rail") + b("stl_rail_s");
    if (!strcmp(w, "#bolted")) return boltedUp + frameUp();
    if (!strcmp(w, "#plans")) return PlanCount();
    if (!strcmp(w, "#gates")) return GateCount();
    if (!strcmp(w, "#floors")) return b("stl_m_slab") + b("stl_m_plate") / 4 + (b("stl_m_slab4") + b("stl_m_slab_c")) / 2 + b("stl_m_slab_q") / 4 + b("stl_m_slab_c4") / 8;
    if (!strcmp(w, "#tops")) { double k = 0; for (auto& t : FRAMETOPS) if (!frameSlab(t.id) && !frameForm(t.id)) k += b(t.id) * t.hx * t.hz / (t.cut ? 32 : 16); return k; }
    if (!strcmp(w, "#walls")) return b("stl_m_wall") + b("stl_m_win") + b("stl_m_glass") + b("stl_m_gate") + b("stl_m_door") + b("stl_m_wall_d") + b("stl_m_win_d") + (b("stl_m_wall4") + b("stl_m_win4") + b("stl_m_door4") + b("stl_m_wall_d4") + b("stl_m_win_d4")) / 2;
    if (!strcmp(w, "#bearings")) return b("stl_embed") + b("stl_embed2");
    if (!strcmp(w, "#feeds")) return b("stl_feed") + b("stl_dump");
    if (!strcmp(w, "#sections")) return b("stl_cv6") + b("stl_cv12") + b("stl_cv24") + b("stl_cvr") + b("stl_belt");
    if (!strcmp(w, "#stackers")) return b("stl_stk") + b("stl_stkb");
    if (!strcmp(w, "#sold")) return now_.sold;
    if (!strcmp(w, "#steam")) return now_.steam;
    if (!strcmp(w, "#coal")) return coalReady;
    if (!strcmp(w, "#bunker")) return bunkersOn;
    if (!strcmp(w, "#logs")) return logsDone;
    if (!strcmp(w, "#belts")) return powered("stl_belt") + powered("stl_incline") + powered("stl_cv12") + powered("stl_cv6") + powered("stl_cv24") + powered("stl_cvr");
    if (!strcmp(w, "#pipes")) return b("stl_pipe") + b("stl_pipe6") + b("stl_pipe_x");
    if (w[1] == 'w' || w[1] == 't' || w[1] == 'f' || w[1] == 'o') return OilCount(w);
    if (!strcmp(w, "#lights")) return lightsOff ? 0 : powered("stl_lamp");
    if (!strcmp(w, "#gravel")) return floor(gravelDone);
    if (!strcmp(w, "#mined")) return minedOf();
    if (!strcmp(w, "#steelmade")) return floor(steelOf());
    if (!strcmp(w, "#made")) return partsOf();
    if (!strcmp(w, "#surveyed")) return SurveyCount();
    if (!strcmp(w, "#scaled")) return loadsWeighed;
    if (!strcmp(w, "#exact")) return loadsExact;
    double m = 0;
    if (!strcmp(w, "#hydro")) for (auto& q : nodes) { if ((q.kind == K_HYDRO || q.kind == K_WHEEL) && q.paid) m += q.mw; }
    if (!strcmp(w, "#yard")) for (auto& q : nodes) m += q.kind == K_TRAFO && q.paid && q.cap > 0;
    if (!strcmp(w, "#low") || !strcmp(w, "#mid") || !strcmp(w, "#high")) for (auto& e : lines) m += nodes[e.a].volt == (w[1] == 'h' ? 2 : w[1] == 'm' ? 1 : 0);
    return m;
}
static bool met(int c) { for (const Part& p : CONTRACTS[c].part) if (p.what && have(p.count) + 0.001 < p.need) return false; return true; }
typedef unsigned long long Bits;
static Bits doneMask, orderLevels;                             // orderLevels: a decimal digit for each kind of order
static bool contracts_ = true;                                // the setting
static int jobOf(const Client& c) { if (!contracts_) return -1; for (int j : c.jobs) { if (j < 0) break; if (!(doneMask >> j & 1)) return j; } return -1; }

// ---- supply orders: keep something running for a while, with a time limit. They come back, bigger each time
struct Order { const char* name; const char* what; const char* count; double need[6]; int minutes[6]; int pay; };   // pay: for one of them for a minute
static const Order ORDERS[] = {
    { "Power order", "MW sold", "#sold", { 2, 5, 10, 15, 20, 30 }, { 5, 5, 8, 8, 10, 10 }, 200 },
    { "Crushing order", "crushers running", "@stl_crusher", { 1, 1, 2, 2, 3, 3 }, { 5, 10, 8, 12, 10, 15 }, 700 },
    { "Hoisting order", "winders running", "@stl_winder", { 1, 1, 1, 2, 2, 2 }, { 5, 10, 15, 8, 12, 15 }, 600 },
    { "Water order", "pumps running", "@stl_pump", { 1, 1, 2, 2, 3, 3 }, { 5, 10, 8, 12, 10, 15 }, 300 },
    { "Conveyor order", "conveyors running", "#belts", { 4, 8, 8, 12, 12, 16 }, { 5, 5, 10, 8, 12, 12 }, 60 },
    { "Steam order", "MW of steam power", "#steam", { 10, 15, 20, 25, 40, 50 }, { 5, 8, 10, 10, 12, 15 }, 150 },
    { "Oil order", "pumpjacks running", "@stl_pjack", { 1, 1, 2, 2, 3, 4 }, { 5, 10, 8, 12, 10, 15 }, 400 },
};
static const int NORD = sizeof ORDERS / sizeof *ORDERS;
static int orderOn = -1; static double orderDone, orderLeft; static double rest[NORD];      // seconds run, seconds left, seconds till the next offer
static int level(int k) { Bits v = orderLevels; while (k--) v /= 10; return std::min<int>(5, (int)(v % 10)); }
static int payOf(int k) { const int l = level(k); return (int)(ORDERS[k].need[l] * ORDERS[k].minutes[l] * ORDERS[k].pay); }
 static DWORD metSince[NCON]; static double officeAt[2]; static bool officeKnown;

static Bits Load(const char* setting, const double* at) {
    static char list[24000]; snprintf(list, sizeof list, "%s", LongGet(ml, MOD, setting).c_str());
    Bits m = 0;
    for (char* p = strtok(list, ","); p; p = strtok(0, ",")) { int x, z; Bits v; if (sscanf(p, "%d.%d=%llu", &x, &z, &v) == 3 && hypot(x - at[0], z - at[1]) < 3) m = v; }
    return m;
}
static void Save(const char* setting, const double* old, const double* at, Bits value) {
    static char list[24000]; snprintf(list, sizeof list, "%s", LongGet(ml, MOD, setting).c_str());
    std::string out;
    for (char* p = strtok(list, ","); p; p = strtok(0, ",")) {
        int x, z; Bits v;
        if (sscanf(p, "%d.%d=%llu", &x, &z, &v) != 3 || hypot(x - at[0], z - at[1]) < 3 || (old && hypot(x - old[0], z - old[1]) < 3)) continue;
        out += (out.empty() ? "" : ",") + std::string(p);
    }
    char b[80]; snprintf(b, sizeof b, "%d.%d=%llu", (int)lround(at[0]), (int)lround(at[1]), value);
    out += (out.empty() ? "" : ",") + std::string(b);
    LongSet(ml, MOD, setting, out);
}

// lists of name@x.z=number. A name can come back in another save, so its place must fit too
struct Kept { std::string name; double x, z; int v; };
static std::map<std::string, std::pair<double, double>> savedAt;
static bool Recall(const char* setting, const char* name, const double* at, int* v) {
    static char list[24000]; snprintf(list, sizeof list, "%s", LongGet(ml, MOD, setting).c_str());
    const std::string s = std::string(",") + list, key = std::string(",") + name + "@";
    for (size_t a = s.find(key); a != std::string::npos; a = s.find(key, a + 1)) { int x, z, k; if (sscanf(s.c_str() + a + key.size(), "%d.%d=%d", &x, &z, &k) == 3 && hypot(x - at[0], z - at[2]) < 6) { *v = k; return true; } }
    return false;
}
static void Keep(const char* setting, const std::vector<Kept>& now) {
    static char list[24000]; snprintf(list, sizeof list, "%s", LongGet(ml, MOD, setting).c_str());
    std::vector<std::string> out;
    for (char* p = strtok(list, ","); p; p = strtok(0, ",")) {
        char name[96]; int x, z, v; if (sscanf(p, "%95[^@]@%d.%d=%d", name, &x, &z, &v) != 4) continue;
        bool mine = false; for (auto& k : now) if (k.name == name) { auto o = savedAt.find(k.name); mine |= hypot(x - k.x, z - k.z) < 6 || (o != savedAt.end() && hypot(x - o->second.first, z - o->second.second) < 2); }
        if (!mine) out.push_back(p);
    }
    for (auto& k : now) { char b[160]; snprintf(b, sizeof b, "%s@%d.%d=%d", k.name.c_str(), (int)lround(k.x), (int)lround(k.z), k.v); out.push_back(b); savedAt[k.name] = std::make_pair((double)lround(k.x), (double)lround(k.z)); }
    std::string s; size_t from = 0, len = 0; for (auto& o : out) len += o.size() + 1;
    while (len > 11000 && from < out.size()) len -= out[from++].size() + 1;             // the oldest go first
    for (size_t i = from; i < out.size(); i++) s += (s.empty() ? "" : ",") + out[i];
    static std::map<std::string, std::string> last; if (last[setting] != s) { LongSet(ml, MOD, setting, s); last[setting] = s; }
}
static void Meet(int n) {                                      // boxes and stations seen for the first time, and those gone
    std::map<std::string, bool> here;
    for (int i = 0; i < n; i++) {
        const bool box = fuelThing(all[i].id), st = !strcmp(all[i].id, "stl_tp_base"); if (!box && !st) continue;
        here[all[i].name] = true; int v;
        if (box && !coal.count(all[i].name)) coal[all[i].name] = Recall("coal", all[i].name, all[i].at, &v) ? std::min(1000, std::max(0, v)) / 1000.0 : buyCoal && !strcmp(all[i].id, "stl_fuel");
        if (st && !heats.count(all[i].name)) { Heat h = { 0, false, 0 }; if (Recall("stations", all[i].name, all[i].at, &v)) h.stop = v >= 1000, h.heat = std::min(100, std::max(0, v % 1000)) / 100.0; heats[all[i].name] = h; }
    }
    for (auto it = coal.begin(); it != coal.end();) if (here.count(it->first)) ++it; else { savedAt.erase(it->first); it = coal.erase(it); }
    for (auto it = heats.begin(); it != heats.end();) if (here.count(it->first)) ++it; else { savedAt.erase(it->first); it = heats.erase(it); }
}
static void KeepAll(int n) {
    std::vector<Kept> a, b;
    for (int i = 0; i < n; i++) {
        if (fuelThing(all[i].id)) a.push_back({ all[i].name, all[i].at[0], all[i].at[2], (int)lround(coal[all[i].name] * 1000) });
        if (!strcmp(all[i].id, "stl_tp_base")) { const Heat& h = heats[all[i].name]; b.push_back({ all[i].name, all[i].at[0], all[i].at[2], (h.stop ? 1000 : 0) + (int)lround(h.heat * 100) }); }
    }
    if (!a.empty()) Keep("coal", a);
    if (!b.empty()) Keep("stations", b);
    { static double lw = -1; if (officeKnown && loadsWeighed != lw) { lw = loadsWeighed; if (lw > 0) Save("loads_exact", NULL, officeAt, (Bits)loadsExact), Save("loads_weighed", NULL, officeAt, (Bits)lw), Save("tonnes_weighed", NULL, officeAt, (Bits)tonnesWeighed); } }
    static double l_, g_, i_, s_, p_; if (officeKnown && (l_ != logsDone || g_ != floor(gravelDone) || fabs(minedDone - i_) >= 5 || floor(steelOf()) != s_ || partsOf() != p_)) { s_ = floor(steelOf()); p_ = partsOf(); Save("steel_made", NULL, officeAt, (Bits)s_); Save("parts_made", NULL, officeAt, (Bits)p_); l_ = logsDone; g_ = floor(gravelDone); i_ = minedDone; Save("logs", NULL, officeAt, (Bits)logsDone); Save("gravel", NULL, officeAt, (Bits)gravelDone); Save("mined", NULL, officeAt, (Bits)minedDone); }
}

// ---- the site's account. The game's own sale adds the price to a double in the site just before it logs "sell: ..."
static uint32_t moneyAt; static bool moneyLooked;
static void FindMoney() {
    moneyLooked = true;
    uint8_t* g = ml->game; if (!g || g[0] != 'M' || g[1] != 'Z') { ml->Log(MOD, "the game's code was not found: nothing is paid"); return; }
    const IMAGE_NT_HEADERS64* nt = (const IMAGE_NT_HEADERS64*)(g + *(const int32_t*)(g + 0x3C));
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt); uint32_t tl = 0, th = 0;
    static const char want[] = "sell: %splayer %d sold"; const size_t wn = sizeof want - 1; std::vector<uint32_t> str;
    for (int k = 0; k < nt->FileHeader.NumberOfSections; k++) {
        const uint32_t lo = s[k].VirtualAddress, hi = lo + std::min(s[k].Misc.VirtualSize, s[k].SizeOfRawData ? s[k].Misc.VirtualSize : 0);
        if (!strncmp((const char*)s[k].Name, ".text", 5)) { tl = lo; th = hi; }
        else if (!strncmp((const char*)s[k].Name, ".rdata", 6)) for (uint32_t i = lo + 1; i + wn < hi; i++) if (g[i] == 's' && !g[i - 1] && !memcmp(g + i, want, wn)) str.push_back(i);
    }
    for (uint32_t i = tl; i + 7 < th && !str.empty(); i++) {
        if ((g[i] != 0x48 && g[i] != 0x4C) || g[i + 1] != 0x8D || (g[i + 2] & 0xC7) != 5) continue;
        int32_t d; memcpy(&d, g + i + 3, 4);
        if (std::find(str.begin(), str.end(), i + 7 + d) == str.end()) continue;
        for (uint32_t j = i > tl + 0x80 ? i - 0x80 : tl; j < i; j++)
            if (g[j] == 0xC5 && g[j + 1] == 0xFB && g[j + 2] == 0x11 && (g[j + 3] & 0xC0) == 0x80 && (g[j + 3] & 7) != 4) {
                uint32_t v; memcpy(&v, g + j + 4, 4); if (v > 0x1000 && v < 0x100000 && v % 8 == 0) { moneyAt = v; break; }
            }
        break;
    }
    ml->Log(MOD, moneyAt ? "the account is at site+0x%X" : "the account was not found: nothing is paid", moneyAt);
}
static double* Account(uintptr_t site) {
    if (!moneyLooked) FindMoney();
    if (!moneyAt) return NULL;
    double* p = (double*)(site + moneyAt); MEMORY_BASIC_INFORMATION mb;
    if (!VirtualQuery(p, &mb, sizeof mb) || mb.State != MEM_COMMIT || !(mb.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) || (mb.Protect & PAGE_GUARD)) return NULL;
    return std::isfinite(*p) && fabs(*p) < 1e12 ? p : NULL;
}

// ---- cables and rotors: drawings only
struct Draw { double at[3]; float yaw; int kind; double thick, spin; bool load; struct { bool on; double a[3], b[3], r; } seg[63]; };   // kind: 0 pole or tower, 1 rotor, 2 solar table, 3 smoke, 4 steam (thick: how much), 5 the pipe of a hydro turbine, 6 a belt (seg 0: its run in the piece; thick: how far it has moved; spin: how fast), 7 a lit lamp
static std::vector<Draw> draws; static std::unordered_map<long long, std::vector<int>> cells; static SRWLOCK drawLock = SRWLOCK_INIT;
static volatile DWORD drawSeen; static volatile double windNow = 0.7;
struct Box { double at[3], speed, level; bool wood, can; std::string name; int heap = -1; }; static std::vector<Box> boxes_;      // heap: a bulk box, and which of its heaps shows
static const double NOSE = 2.75, HUB = 4.0, ROD = 0.18, RODR = 0.02, CABLE = 0.03;
#include "meter.h"
static long long cell(double x, double z) { return (long long)floor(x) * 1000003ll + (long long)floor(z); }
// thousands of things are drawn in every picture, and few are near anything that moves or hangs here: a map of the 1 m squares that matter, and of the drawings changed before, says so at once
static unsigned char drawMap[2][8192], boxMap[2][1024], wasMap[8192]; static volatile int drawSide, boxSide;
static unsigned cellBit(long long k) { return (unsigned)(((unsigned long long)k * 0x9E3779B97F4A7C15ull) >> 48); }
static unsigned itemBit(const void* p) { return cellBit((long long)(uintptr_t)p >> 4); }
static void DrawMap(); static int rowsOrColumns;                                      // how the item keeps its axes: 1 one a row, 2 one a column, 0 not known yet
#include "oil.h"
static void Picture() {
    std::vector<Draw> d; std::unordered_map<int, int> of;
    char v[8] = ""; ml->Setting(MOD, "cables", v, sizeof v);
    for (int i = 0; i < (int)nodes.size(); i++) {
        const Node& q = nodes[i]; const bool lamp = q.user && !strcmp(q.user->id, "stl_lamp"); if (q.kind != K_LINE && q.kind != K_WIND && q.kind != K_SOLAR && !lamp) continue;
        Draw w; memset(&w, 0, sizeof w); w.yaw = q.yaw; w.kind = q.kind == K_WIND ? 1 : q.kind == K_SOLAR || lamp ? 2 : 0;
        memcpy(w.at, all[q.i].at, sizeof w.at); if (w.kind == 2 && !lamp) { const double post[3] = { 2.4, 0, -1.2 }; SB_World(all[q.i].at, q.yaw, post, w.at); } of[i] = (int)d.size(); d.push_back(w);
        if (w.kind == 1 && hostOf[q.i] >= 0) { const int h = hostOf[q.i]; Draw c; memset(&c, 0, sizeof c); c.kind = 8; c.yaw = all[h].yaw; memcpy(c.at, all[h].at, sizeof c.at); d.push_back(c); }
    }
    if (strcmp(v, "no")) {
        std::vector<int> slot(nodes.size());
        for (const Edge& e : lines) {
            double A[3][3], B[3][3]; Ends(nodes[e.a], A); Ends(nodes[e.b], B);
            const double dx = nodes[e.b].at[0] - nodes[e.a].at[0], dz = nodes[e.b].at[2] - nodes[e.a].at[2];
            auto side = [&](const double* p, const double* c) { return (p[0] - c[0]) * dz - (p[2] - c[2]) * dx; };
            const bool swap = side(A[0], nodes[e.a].at) * side(B[0], nodes[e.b].at) < 0;      // or two cables would cross
            const int sa = slot[e.a]++, sb = slot[e.b]++;
            for (int k = 0; k < 3; k++) {
                const double* a = A[k]; const double* b = B[swap ? 2 - k : k]; const double sag = 0.025 * e.d;
                auto pt = [&](double t, double* o) { for (int j = 0; j < 3; j++) o[j] = a[j] + (b[j] - a[j]) * t; o[1] -= 4 * sag * t * (1 - t); };
                for (int s = 0; s < 3; s++) {              // each end draws its own half
                    auto& x = d[of[e.a]].seg[sa * 9 + k * 3 + s]; x.on = true; pt(s / 6.0, x.a); pt((s + 1) / 6.0, x.b);
                    auto& y = d[of[e.b]].seg[sb * 9 + k * 3 + s]; y.on = true; pt(1 - s / 6.0, y.a); pt(1 - (s + 1) / 6.0, y.b);
                }
            }
        }
        auto run = [](const double* a, const double* b, double sag, double t, double* o) { for (int j = 0; j < 3; j++) o[j] = a[j] + (b[j] - a[j]) * t; o[1] -= 4 * sag * t * (1 - t); };
        std::vector<int> used(nodes.size());
        for (const Cable& e : drops) {                         // the pole draws all of it
            for (int f = 0; f < e.phases; f++) { const int k = 27 + 3 * used[e.pole]++; for (int s = 0; s < 3; s++) { auto& x = d[of[e.pole]].seg[k + s]; x.on = true; x.r = e.phases == 3 ? 0.026 : 0.02; run(e.a[f], e.b[f], e.sag, s / 3.0, x.a); run(e.a[f], e.b[f], e.sag, (s + 1) / 3.0, x.b); } }
        }
        std::fill(used.begin(), used.end(), 0);
        for (const Edge& e : rows) for (int side = 0; side < 2; side++) {
            const int me = side ? e.b : e.a, other = side ? e.a : e.b, k = 2 * used[me]++;
            for (int s = 0; s < 2; s++) { auto& x = d[of[me]].seg[k + s]; x.on = true; run(nodes[me].wire, nodes[other].wire, 0.04 * e.d, s / 4.0, x.a); run(nodes[me].wire, nodes[other].wire, 0.04 * e.d, (s + 1) / 4.0, x.b); }
        }
    }
    for (size_t k = 0; k < stations.size(); k++) {
        const Station& t = stations[k]; const double heat = heats[t.name].heat; if (!t.missing.empty() || heat < 0.05) continue;
        const double stack[3] = { 0.4, 16.31, -2.5 }, tower[3] = { 9.6, 0.3, -3 };
        for (int s = 0; s < 2; s++) { Draw w; memset(&w, 0, sizeof w); SB_World(t.at, t.yaw, s ? tower : stack, w.at); w.yaw = t.yaw; w.kind = 3 + s; w.thick = s ? 0.4 + 0.6 * std::min(1.0, t.load / STEAM_MW) : 0.35 + 0.65 * std::min(1.0, t.load / STEAM_MW); d.push_back(w); }
    }
    // moving belts: cleats that run along, and lumps when something is on them
    static const struct { const char* id; double a[3], b[3]; } RUNS[] = { { "stl_cv12", { 0, 1.23, -5.98 }, { 0, 1.23, 5.98 } }, { "stl_cv6", { 0, 1.23, -2.98 }, { 0, 1.23, 2.98 } }, { "stl_belt", { 0, 0.47, -5.9 }, { 0, 0.47, 5.9 } }, { "stl_incline", { 0, 0.39, -6 }, { 0, 6.34, 6 } }, { "stl_cv24", { 0, 1.23, -11.98 }, { 0, 1.23, 11.98 } }, { "stl_cvr", { 0, 1.23, -5.98 }, { 0, 5.23, 5.98 } }, { "stl_stkb", { 0, 1.75, -2.15 }, { 0, 8.764, 14.5 } }, { "stl_stk", { 0, 1.7, -1.4 }, { 0, 5.354, 7.3 } }, { "stl_chip", { 0.5, 1.4, 0 }, { 4.2, 3.93, 0 } }, { "stl_tp_feed", { -2.9, 1.43, 0 }, { 3.0, 5.324, 0 } } };
    static std::map<std::string, double> moved; static DWORD movedAt; const DWORD now_t = GetTickCount(); const double ds = movedAt ? std::min(3.0, (now_t - movedAt) / 1000.0) : 0; movedAt = now_t;
    for (auto& u : up_) for (auto& run_ : RUNS) if (!strcmp(run_.id, u.id)) {
        double speed = 0; int way = 1; bool load = false;
        if (!strcmp(u.id, "stl_tp_feed")) { for (size_t k = 0; k < stations.size(); k++) if (flat(stations[k].at, u.at) < 16 && stations[k].load > 0.1) speed = 0.8, load = true; }
        else for (auto& q : nodes) if (q.user && q.on && q.name == u.name) {
            speed = 1.6; auto c = carrying.find(q.name); if (c != carrying.end() && c->second.second > 0) load = true, way = c->second.first;
            if (!strcmp(u.id, "stl_chip")) { speed = 0; for (auto& f : chippers) if (flat(f.second.at, q.at) < 8 && (f.second.stage || f.second.chips > 0.05)) speed = 1.4, load = f.second.busy; }
        }
        Draw x; memset(&x, 0, sizeof x); memcpy(x.at, u.at, sizeof x.at); x.yaw = u.yaw; x.kind = 6; double len = 0; for (int j = 0; j < 3; j++) { x.seg[0].a[j] = run_.a[j]; x.seg[0].b[j] = run_.b[j]; len += (run_.b[j] - run_.a[j]) * (run_.b[j] - run_.a[j]); }
        len = sqrt(len); double& m = moved[u.name]; static std::map<std::string, double> was_; m = fmod(m + was_[u.name] * ds + 10, 1.0); was_[u.name] = way * speed / len; x.thick = m; x.spin = was_[u.name]; x.load = load; d.push_back(x);
    }
    for (auto& t : stand) if (!strcmp(t.id, "stl_oheat") && flameOn.count(t.host)) { Draw w; memset(&w, 0, sizeof w); memcpy(w.at, t.at, sizeof w.at); w.yaw = t.yaw; w.kind = 3; w.thick = 0.3; d.push_back(w); }
    for (auto& q : nodes) if (light(q) && q.on && !lightsOff) { Draw x; memset(&x, 0, sizeof x); memcpy(x.at, q.at, sizeof x.at); x.yaw = q.yaw; x.kind = 7; x.load = !strcmp(q.user->id, "stl_mast"); d.push_back(x); }
    for (auto& e : intakes) if (!e.second.turbine.empty()) for (auto& q : nodes) if (q.kind == K_HYDRO && e.second.turbine == all[q.i].name) {
        Intake& w = e.second; Draw x; memset(&x, 0, sizeof x); memcpy(x.at, q.at, sizeof x.at); x.yaw = q.yaw; x.kind = 5;
        std::vector<double> now_; for (double v : w.ground) now_.push_back(round(v * 10) / 10); for (int j = 0; j < 3; j++) now_.push_back(w.way.from[j]), now_.push_back(w.way.to[j]), now_.push_back(w.way.in[j]); if (now_ != w.madeOf_) w.madeOf_ = now_, w.rods = Penstock(w.way, w.ground);      // only when the ground or an end has changed
        for (size_t k = 0; k < w.rods.size() && k < (size_t)PEN_RODS; k++) { auto& g_ = x.seg[k]; g_.on = true; g_.r = w.rods[k].r; memcpy(g_.a, w.rods[k].a, 24); memcpy(g_.b, w.rods[k].b, 24); }
        d.push_back(x);
    }
    std::unordered_map<long long, std::vector<int>> c;
    for (int i = 0; i < (int)d.size(); i++) { if (d[i].kind == 6) { long long last = -1; for (int k = 0; k < 48; k++) { double p[3], w[3]; for (int j = 0; j < 3; j++) p[j] = d[i].seg[0].a[j] + (d[i].seg[0].b[j] - d[i].seg[0].a[j]) * (k / 47.0); SB_World(d[i].at, d[i].yaw, p, w); for (int o = 0; o < 4; o++) { const long long k2 = cell(w[0] + (o & 1 ? 0.06 : -0.06), w[2] + (o & 2 ? 0.06 : -0.06)); auto& v2 = c[k2]; if (k2 != last && (v2.empty() || v2.back() != i)) v2.push_back(i); last = k2; } } continue; }
        if (d[i].kind == 5 || d[i].kind == 7) { const long long X = (long long)floor(d[i].at[0]), Z = (long long)floor(d[i].at[2]); const int wide = d[i].kind == 7 ? 3 : 1; for (int u = -wide; u <= wide; u++) for (int v2 = -wide; v2 <= wide; v2++) c[cell(X + u + 0.5, Z + v2 + 0.5)].push_back(i); continue; } long long had[4]; int m = 0;
        for (int g = 0; g < 4; g++) { const long long k = cell(d[i].at[0] + (g & 1 ? 0.15 : -0.15), d[i].at[2] + (g & 2 ? 0.15 : -0.15)); bool dup = false; for (int j = 0; j < m; j++) dup |= had[j] == k; if (!dup) { had[m++] = k; c[k].push_back(i); } } }
    AcquireSRWLockExclusive(&drawLock); draws.swap(d); cells.swap(c); DrawMap(); ReleaseSRWLockExclusive(&drawLock);
    drawSeen = GetTickCount();
}
static double angle() {                                        // runs on smoothly while the wind changes
    static double a; static DWORD last; const DWORD t = GetTickCount(); if (last && t - last < 1000) a = fmod(a + (t - last) * 0.001 * (0.35 + 0.95 * windNow), 2 * PI); last = t; return a;
}
static void DrawMap() {                                        // under the lock, whenever one of the three lists is new
    unsigned char* m = drawMap[!drawSide]; memset(m, 0, sizeof drawMap[0]); for (auto* L : { &cells, &frameCells, &moverCells }) for (auto& c : *L) { const unsigned b = cellBit(c.first); m[b >> 3] |= 1 << (b & 7); } drawSide = !drawSide;
}
static void BoxMap() { unsigned char* m = boxMap[!boxSide]; memset(m, 0, sizeof boxMap[0]); for (const Box& b : boxes_) for (int u = -2; u <= 2; u++) for (int v = -2; v <= 2; v++) { const unsigned k = cellBit(cell(b.at[0] + u, b.at[2] + v)) & 8191; m[k >> 3] |= 1 << (k & 7); } boxSide = !boxSide; }
static void OnDraw(uintptr_t, uint8_t* item) {
    struct Was { float ax[12]; double p[3], wrote[3]; float wax[12]; };
    static std::unordered_map<uint8_t*, Was> was;
    if (draws.empty() && was.empty() && boxes_.empty() && movers.empty() && frames.empty()) return;
    float* A = (float*)item; double* p = (double*)(item + 0x40);
    const unsigned ib = itemBit(item), cb = cellBit(cell(p[0], p[2])), bb = cb & 8191;
    if (!(wasMap[ib >> 3] >> (ib & 7) & 1) && !(drawMap[drawSide][cb >> 3] >> (cb & 7) & 1) && !(boxMap[boxSide][bb >> 3] >> (bb & 7) & 1)) return;
    static DWORD swept; if (GetTickCount() - swept > 5000) { swept = GetTickCount(); memset(wasMap, 0, sizeof wasMap); for (auto& w : was) { const unsigned b = itemBit(w.first); wasMap[b >> 3] |= 1 << (b & 7); } }
    auto it = was.find(item);
    if (it != was.end()) {                                     // an item kept from the frame before: start from what it was
        Was& w = it->second;
        // its axes too: the next thing in this slot can stand right where we put the last one. A bin on its legs was drawn as their spout, many times its size
        if (p[0] == w.wrote[0] && p[2] == w.wrote[2] && fabs(p[1] - w.wrote[1]) < 0.2 && !memcmp(A, w.wax, sizeof w.wax)) { memcpy(A, w.ax, sizeof w.ax); memcpy(p, w.p, sizeof w.p); }
        was.erase(it);
    }
    if (GetTickCount() - drawSeen > 3000) return;
    AcquireSRWLockShared(&drawLock);
    struct Free { ~Free() { ReleaseSRWLockShared(&drawLock); } } free_;
    for (const Box& b : boxes_) {                              // the coal in a box: squashed onto its floor as it burns, whichever way the box leans
        const double dx = p[0] - b.at[0], dy = p[1] - b.at[1], dz = p[2] - b.at[2], far_ = dx * dx + dy * dy + dz * dz;
        if (b.can || (b.level > 0.995 && b.heap < 0) || far_ > 2.5 || far_ < 0.2) continue;
        const int s = rowsOrColumns == 2 ? 4 : 1, o = rowsOrColumns == 2 ? 1 : 4; const double up[3] = { A[o], A[o + s], A[o + 2 * s] };
        const int layer = b.wood || b.heap >= 0 ? std::min(b.wood ? 3 : 2, std::max(0, (int)lround((dx * up[0] + dy * up[1] + dz * up[2] - 0.9) / 0.07))) : 0; const double h = 0.9 + 0.07 * layer;
        const double ex = dx - h * up[0], ey = dy - h * up[1], ez = dz - h * up[2], tol = 0.03 + b.speed / 25;
        if (ex * ex + ey * ey + ez * ez > tol * tol) continue;
        if (b.wood && layer < b.level * 4 - 0.02) return;      // this layer of logs is there
        Was w; memcpy(w.ax, A, sizeof w.ax); memcpy(w.p, p, sizeof w.p); const bool gone_ = b.wood || (b.heap >= 0 && (layer != b.heap || b.level < 0.004)); const double L = gone_ ? 0.002 : std::max(0.01, b.level);
        for (int j = 0; j < 3; j++) { A[o + j * s] = (float)(up[j] * L); p[j] -= up[j] * (gone_ ? h - 0.14 : 0.68 * (1 - L) + 0.07 * layer); }
        if (gone_) for (int q = 0; q < 12; q++) if (q % 4 != 3) A[q] *= 0.002f;
        memcpy(w.wrote, p, sizeof w.wrote); memcpy(w.wax, A, sizeof w.wax); was[item] = w; wasMap[ib >> 3] |= 1 << (ib & 7); return;
    }
    {   double X[3], Y[3], Z[3], to[3];
        if (Moved(A, p, X, Y, Z, to)) {
            Was w; memcpy(w.ax, A, sizeof w.ax); memcpy(w.p, p, sizeof w.p);
            for (int j = 0; j < 3; j++) { if (rowsOrColumns == 2) { A[j * 4] = (float)X[j]; A[j * 4 + 1] = (float)Y[j]; A[j * 4 + 2] = (float)Z[j]; } else { A[j] = (float)X[j]; A[4 + j] = (float)Y[j]; A[8 + j] = (float)Z[j]; } p[j] = to[j]; }
            memcpy(w.wrote, p, sizeof w.wrote); memcpy(w.wax, A, sizeof w.wax); if (was.size() > 8192) was.clear(); was[item] = w; wasMap[ib >> 3] |= 1 << (ib & 7); return;
        } }
    auto c = cells.find(cell(p[0], p[2])); if (c == cells.end()) return;
    for (int i : c->second) {
        const Draw& d = draws[i];
        const double x = p[0] - d.at[0], y = p[1] - d.at[1], z = p[2] - d.at[2], C = cos(d.yaw), S = sin(d.yaw);
        const double lx = x * C - z * S, lz = x * S + z * C;   // in the piece
        double X[3], Y[3], Z[3], to[3];
        // what the axes are now, to learn how they are kept
        const double ex[3] = { C, 0, -S };                     // the piece's x axis in the world
        if (!rowsOrColumns && fabs(S) > 0.1 && fabs(A[0] - ex[0]) < 0.02) { if (fabs(A[2] - ex[2]) < 0.02) rowsOrColumns = 1; else if (fabs(A[8] - ex[2]) < 0.02) rowsOrColumns = 2; if (rowsOrColumns) ml->Log(MOD, "draw axes: %s", rowsOrColumns == 1 ? "rows" : "columns"); }
        if (d.kind == 1) {
            if (fabs(lx) > 0.14 || fabs(lz) > 0.14 || !(fabs(y) < 0.2 || (y > 0.33 && y < 0.65))) continue;      // wide: a head that sways a little between two looks at the site turned back to how it was built, and again (30 Dec)
            const double a = angle(), ca = cos(a), sa = sin(a), turn_ = Upwind(), C0 = C, S0 = S;
            const double C = cos(turn_), S = sin(turn_), ax_[3] = { d.at[0] - NOSE * S0, 0, d.at[2] - NOSE * C0 }; (void)C0;      // the whole head turns on its tower, the blades with it
            // turned about the hub, along the piece's z
            X[0] = C * ca; X[1] = sa; X[2] = -S * ca; Y[0] = -C * sa; Y[1] = ca; Y[2] = S * sa; Z[0] = S; Z[1] = 0; Z[2] = C;
            const double r = y - HUB; to[0] = ax_[0] + NOSE * S + Y[0] * r; to[1] = d.at[1] + HUB + Y[1] * r; to[2] = ax_[2] + NOSE * C + Y[2] * r;
        } else if (d.kind == 8) {                              // the nacelle under them, with its bolts
            if (fabs(lx) > 0.14 || fabs(lz) > 0.14 || !(fabs(y) < 0.2 || (y > 0.33 && y < 0.65))) continue;      // wide: a head that sways a little between two looks at the site turned back to how it was built, and again (30 Dec)
            const double t_ = Upwind(); X[0] = cos(t_); X[1] = 0; X[2] = -sin(t_); Y[0] = Y[2] = 0; Y[1] = 1; Z[0] = sin(t_); Z[1] = 0; Z[2] = cos(t_); to[0] = p[0]; to[1] = p[1]; to[2] = p[2];
        } else if (d.kind == 6) {
            const double* a = d.seg[0].a; const double* b = d.seg[0].b; const double u[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, L2 = u[0] * u[0] + u[1] * u[1] + u[2] * u[2];
            const double lp[3] = { lx, y + 0.16, lz }; const double along = u[0] ? (lx - a[0]) / u[0] : (lz - a[2]) / u[2]; const int k = (int)floor(along * 16); if (k < 0 || k > 15) continue;
            const double t0 = (k + 0.5) / 16; if (fabs(lp[0] - a[0] - u[0] * t0) > 0.025 || fabs(lp[2] - a[2] - u[2] * t0) > 0.025 || fabs(lp[1] - a[1] - u[1] * t0) > 0.1) continue;
            const bool lump = k & 1; if (lump && !d.load) return;
            double f = fmod(t0 + (lump ? 0.013 * (k % 5) : 0) + d.thick + d.spin * std::min(1500u, (unsigned)(GetTickCount() - drawSeen)) * 0.001 + 4, 1.0); const double len = sqrt(L2);
            const double over = lump ? 0.04 : 0.015, side_ = lump ? 0.05 * ((k * 7) % 5 - 2) / 2 : 0; double p1[3], w1[3], w0[3], w2[3];
            for (int j = 0; j < 3; j++) p1[j] = a[j] + u[j] * f; p1[1] += over; if (u[0]) p1[2] += side_; else p1[0] += side_;
            SB_World(d.at, d.yaw, p1, w1); SB_World(d.at, d.yaw, a, w0); SB_World(d.at, d.yaw, b, w2);
            double z_[3] = { (w2[0] - w0[0]) / len, (w2[1] - w0[1]) / len, (w2[2] - w0[2]) / len }; const double h = hypot(z_[0], z_[2]); X[0] = z_[2] / h; X[1] = 0; X[2] = -z_[0] / h;
            Y[0] = z_[1] * X[2] - z_[2] * X[1]; Y[1] = z_[2] * X[0] - z_[0] * X[2]; Y[2] = z_[0] * X[1] - z_[1] * X[0];
            const double half_ = std::min(len / 15, std::max(0.05, std::min(f, 1 - f) * len)), sx = lump ? 5.0 + 0.6 * (k * 5 % 3) : 7.6, sy = lump ? 1.1 + 0.35 * (k * 3 % 4) : 0.25, sz = lump ? half_ / 0.05 : 0.7;
            for (int j = 0; j < 3; j++) { X[j] *= sx; Y[j] *= sy; Z[j] = z_[j] * sz; to[j] = w1[j]; }
        } else if (d.kind == 7) {                              // the bright glass comes out of the lamp's head
            static const double ONE[1][9] = { { 0, 9.3, 2.15, 0.17, 0.012, 0.36, 0, -0.095, 0 } }, FOUR[4][9] = { { -0.8, 9.35, 0.1, 0.19, 0.15, 0.008, 0, 0, 0.125 }, { -0.27, 9.35, 0.1, 0.19, 0.15, 0.008, 0, 0, 0.125 }, { 0.27, 9.35, 0.1, 0.19, 0.15, 0.008, 0, 0, 0.125 }, { 0.8, 9.35, 0.1, 0.19, 0.15, 0.008, 0, 0, 0.125 } };
            const double(*G)[9] = d.load ? FOUR : ONE; int k = 0; const int m = d.load ? 4 : 1; while (k < m && (fabs(lx - G[k][0]) > 0.03 || fabs(lz - G[k][2]) > 0.03 || fabs(y - G[k][1]) > 0.12)) k++;
            if (k == m) continue;
            const double* q = G[k]; const double p1[3] = { q[0] + q[6], q[1] + q[7], q[2] + q[8] }; SB_World(d.at, d.yaw, p1, to); const double a = 1 / 0.03;
            X[0] = C * q[3] * a; X[1] = 0; X[2] = -S * q[3] * a; Y[0] = 0; Y[1] = q[4] * a; Y[2] = 0; Z[0] = S * q[5] * a; Z[1] = 0; Z[2] = C * q[5] * a;
        } else if (d.kind == 3 || d.kind == 4) {                              // puffs, one after another: up, wider, off with the wind, gone
            const int k = (int)lround((y - 2) / 0.25), n = d.kind == 3 ? 10 : 8;
            if (k < 0 || k >= n || fabs(lx) > 0.02 || fabs(lz) > 0.02 || fabs(y - 2 - 0.25 * k) > 0.05) continue;
            const double T = d.kind == 3 ? 10 : 7, t = fmod(GetTickCount() * 0.001 / T + (double)k / n, 1.0), top = d.kind == 3 ? 8.2 : 6.4, rise = d.kind == 3 ? 13 : 7, blow = (d.kind == 3 ? 9 : 4) * (0.4 + windNow) * t * t;
            double R = (d.kind == 3 ? 0.65 + 1.7 * t : 1.5 + 1.0 * t) * sqrt(d.thick); if (t > 0.7) R *= (1 - t) / 0.3; if (t < 0.08) R *= t / 0.08;
            const double S_ = std::max(0.02, R / 0.12); to[0] = d.at[0] + cos(WindDir()) * blow; to[1] = d.at[1] + top + rise * t; to[2] = d.at[2] + sin(WindDir()) * blow;
            for (int j = 0; j < 3; j++) X[j] = j == 0 ? S_ : 0, Y[j] = j == 1 ? S_ : 0, Z[j] = j == 2 ? S_ : 0;
        } else {
            int a = (int)lround(lx / 0.06) + 1, b = (int)lround((y - 0.8) / 0.25), c_ = (int)lround(lz / 0.06) + 1, own = -1;
            if (d.kind == 5) {                                 // six by four by two, inside the generator
                const int u = (int)lround((lx + 0.45) / 0.18), w = (int)lround((lz + 0.5) / 0.2), v = (int)lround((y - 2.6) / 0.35);
                if (u < 0 || u > 5 || w < 0 || w > 3 || v < 0 || v > 1 || fabs(lx + 0.45 - 0.18 * u) > 0.03 || fabs(lz + 0.5 - 0.2 * w) > 0.03 || fabs(y - 2.6 - 0.35 * v) > 0.12) continue;
                own = (v * 4 + w) * 6 + u;
            } else {
            const bool mid = a == 1 && c_ == 1;                // the middle belongs to the solar tables' rods, and to other bodies on a pole
            if (a < 0 || a > 2 || b < 0 || b > 7 || c_ < 0 || c_ > 2 || (d.kind == 2) != mid || (d.kind == 2 && b > 5)) continue;
            if (fabs(lx - 0.06 * (a - 1)) > 0.015 || fabs(lz - 0.06 * (c_ - 1)) > 0.015 || fabs(y - 0.8 - 0.25 * b) > 0.11) continue;
            }
            const int cell_ = a * 3 + c_, rod = own >= 0 ? own : d.kind == 2 ? b : b * 8 + cell_ - (cell_ > 4); if (rod > 62) continue;
            const auto& s = d.seg[rod]; if (!s.on) continue;
            double L = 0; for (int j = 0; j < 3; j++) { Z[j] = s.b[j] - s.a[j]; L += Z[j] * Z[j]; to[j] = (s.a[j] + s.b[j]) / 2; }
            L = sqrt(L); if (L < 0.01) continue;
            const double h = hypot(Z[0], Z[2]); if (h < 1e-6) continue;
            X[0] = Z[2] / h; X[1] = 0; X[2] = -Z[0] / h;       // Y = Z x X, so the three stay right-handed
            const double u[3] = { Z[0] / L, Z[1] / L, Z[2] / L };
            Y[0] = u[1] * X[2] - u[2] * X[1]; Y[1] = u[2] * X[0] - u[0] * X[2]; Y[2] = u[0] * X[1] - u[1] * X[0];
            for (int j = 0; j < 3; j++) { X[j] *= (s.r > 0 ? s.r : CABLE) / RODR; Y[j] *= (s.r > 0 ? s.r : CABLE) / RODR; Z[j] /= ROD; }
        }
        Was w; memcpy(w.ax, A, sizeof w.ax); memcpy(w.p, p, sizeof w.p);
        for (int j = 0; j < 3; j++) {
            if (rowsOrColumns == 2) { A[j * 4] = (float)X[j]; A[j * 4 + 1] = (float)Y[j]; A[j * 4 + 2] = (float)Z[j]; }
            else { A[j] = (float)X[j]; A[4 + j] = (float)Y[j]; A[8 + j] = (float)Z[j]; }
            p[j] = to[j];
        }
        memcpy(w.wrote, p, sizeof w.wrote); memcpy(w.wax, A, sizeof w.wax); if (was.size() > 8192) was.clear();
        was[item] = w; wasMap[ib >> 3] |= 1 << (ib & 7); return;
    }
}

// ---- the card
static int page; static DWORD cardUntil;
static void clock_(double s, char* o, size_t n) { const int v = (int)ceil(std::max(0.0, s)); snprintf(o, n, "%d:%02d", v / 60, v % 60); }
// returns the order this page offers, or -1
#include "place.h"
#include "layout.h"
#include "menu.h"
#include "stage.h"
static int Card(bool host) {
    static char title[48], state[112], hint[96]; char back[24] = "", next[24] = "", take[24] = "";
    ml->KeyName(MOD, "back", back, sizeof back); ml->KeyName(MOD, "next", next, sizeof next); ml->KeyName(MOD, "take", take, sizeof take);
    std::vector<int> jobs, offers; for (int i = 0; i < (int)(sizeof CLIENTS / sizeof *CLIENTS); i++) if (jobOf(CLIENTS[i]) >= 0) jobs.push_back(i);
    if (now_.offices && host && (contracts_ || orderOn >= 0)) { if (orderOn >= 0) offers.push_back(orderOn); else for (int k = 0; k < NORD; k++) if (have(ORDERS[k].count) > 0) offers.push_back(k); }
    const int np = std::min<int>(5, (int)problems.size()), nj = (int)jobs.size(), pages = 1 + np + nj + (int)offers.size();
    page = ((page % pages) + pages) % pages;
    MLCard c; memset(&c, 0, sizeof c); int offered = -1; hint[0] = 0; char t1[16], t2[16];
    c.keys = 2; c.key[0] = back; c.what[0] = "Back"; c.key[1] = next; c.what[1] = "Next";
    if (page == 0) {
        const Totals& t = now_; int done = 0; for (int i = 0; i < NCON; i++) done += doneMask >> i & 1;
        snprintf(title, sizeof title, "Grid office");
        if (!t.offices) snprintf(state, sizeof state, "Place a grid office to get paid");
        else snprintf(state, sizeof state, "%s$%.0f a minute. Making %.1f MW, using %.1f, selling %.1f", t.perMin < -0.5 ? "-" : "", fabs(t.perMin), t.wind + t.solar + t.hydro + t.steam + t.genset + t.other, t.used, t.sold);
        if (orderOn >= 0) { clock_(orderLeft, t1, sizeof t1); snprintf(hint, sizeof hint, "%s under way, %s left", ORDERS[orderOn].name, t1); }
        else if (t.bought > 0.05) snprintf(hint, sizeof hint, "Buying %.1f MW from the grid", t.bought);
        else if (!contracts_) snprintf(hint, sizeof hint, "%s line: sells up to %.0f MW", officeVolt == 2 ? "Tower" : officeVolt == 1 ? "Medium" : officeVolt == 0 ? "Wooden" : "No", lineSells);
        else if (!host) snprintf(hint, sizeof hint, "The host's office keeps the contracts");
        else snprintf(hint, sizeof hint, "%d of %d contracts done. %s line: sells up to %.0f MW", done, NCON, officeVolt == 2 ? "Tower" : officeVolt == 1 ? "Medium" : officeVolt == 0 ? "Wooden" : "No", lineSells);
    } else if (page <= np) {
        snprintf(title, sizeof title, "Needs attention"); snprintf(state, sizeof state, "%s", problems[page - 1].c_str());
    } else if (page <= np + nj) {
        const Client& cl = CLIENTS[jobs[page - 1 - np]]; const Contract& q = CONTRACTS[jobOf(cl)]; int num = 0, of = 0;
        for (int j : cl.jobs) { if (j < 0) break; of++; if (j == jobOf(cl)) num = of; }
        snprintf(title, sizeof title, "%s: $%d", q.name, q.pay); state[0] = 0;
        for (const Part& p : q.part) if (p.what) { const size_t m = strlen(state); snprintf(state + m, sizeof state - m, "%s%.3g/%d %s", m ? ", " : "", floor(std::min((double)p.need, have(p.count)) * 10) / 10, p.need, p.what); }
        if (host) snprintf(hint, sizeof hint, "%s, job %d of %d%s", cl.name, num, of, now_.offices ? "" : ". Needs a grid office to pay out");
        else if (shared) snprintf(hint, sizeof hint, "%s, job %d of %d", cl.name, num, of); else snprintf(hint, sizeof hint, "%s. The host knows which jobs are already paid", cl.name);
    } else {
        const int k = offers[page - 1 - np - nj], l = level(k); const Order& o = ORDERS[k];
        snprintf(title, sizeof title, "%s %d: $%d", o.name, l + 1, payOf(k));
        if (k == orderOn) {
            clock_(orderDone, t1, sizeof t1); clock_(orderLeft, t2, sizeof t2);
            snprintf(state, sizeof state, "%s of %d:00 done. Now %.3g of %.3g %s", t1, o.minutes[l], floor(have(o.count) * 10) / 10, o.need[l], o.what); snprintf(hint, sizeof hint, "%s left", t2);
            offered = k; c.keys = 3; c.key[2] = take; c.what[2] = "Drop it";
        } else {
            std::string what = o.what; const size_t es = what.find("s running"); if (o.need[l] == 1 && es != std::string::npos) what.erase(es, 1);
            snprintf(state, sizeof state, "Keep %.3g %s for %d minutes. You have %.3g", o.need[l], what.c_str(), o.minutes[l], floor(have(o.count) * 10) / 10);
            if (rest[k] > 0) { clock_(rest[k], t1, sizeof t1); snprintf(hint, sizeof hint, "Open again in %s", t1); }
            else { offered = k; c.keys = 3; c.key[2] = take; c.what[2] = "Take it"; snprintf(hint, sizeof hint, "%d minutes to do it in. No charge if you miss it", o.minutes[l] * 3); }
        }
    }
    c.title = title; c.state = state; if (hint[0]) c.hint = hint;
    ml->Card(&c);
    return offered;
}
static void RunOrder(uintptr_t site, double sec) {
    for (double& r_ : rest) r_ = std::max(0.0, r_ - sec);
    if (orderOn < 0) return;
    const int k = orderOn, l = level(k); const Order& o = ORDERS[k]; char b[96];
    if (have(o.count) + 0.001 >= o.need[l]) orderDone += sec;
    orderLeft -= sec;
    if (orderDone >= o.minutes[l] * 60) {
        double* m = Account(site); if (!m) return;
        const int pay = payOf(k); *m += pay; shiftUsd += pay; orderOn = -1; rest[k] = 300;
        if (l < 5) { Bits d = 1; for (int j = 0; j < k; j++) d *= 10; orderLevels += d; Save("orders", NULL, officeAt, orderLevels); }
        snprintf(b, sizeof b, "%s done: +$%d", o.name, pay);
    } else if (orderLeft <= 0) { orderOn = -1; rest[k] = 60; snprintf(b, sizeof b, "%s ran out of time", o.name); }
    else return;
    ml->Toast(b); ml->Log(MOD, "%s", b);
}

// the card of a station, a box or a loader you stand beside
static bool Beside(const double* me, bool host, bool take) {
    const bool acts = host; host |= shared;                    // a linked guest reads the same cards, the keys are the host's
    static char state[112], hint[96]; MLCard c; memset(&c, 0, sizeof c); state[0] = hint[0] = 0; char key[24] = "";
    if (OilCard(me, host, &c.title, state, sizeof state, hint, sizeof hint)) { c.state = state; if (hint[0]) c.hint = hint; ml->Card(&c); return true; }
    if (BulkCard(me, host, &c.title, state, sizeof state, hint, sizeof hint)) { c.state = state; if (hint[0]) c.hint = hint; ml->Card(&c); return true; }
    for (const Box& b : boxes_) if (!b.can && b.heap < 0 && flat(me, b.at) < 3.8 && fabs(me[1] - b.at[1]) < 4) {
        c.title = b.wood ? "Wood pallet" : "Coal box"; if (!host) snprintf(state, sizeof state, "The host's game keeps count of the fuel");
        else { snprintf(state, sizeof state, b.level < 0.005 ? "Empty" : "%.0f%% full", b.level * 100); snprintf(hint, sizeof hint, "%s", !filling.empty() ? "A loader is filling" : b.wood ? b.level < 0.005 ? "Set it on the table of the log processor" : "Put it on a fuel bay of the power station" : b.level < 0.005 ? "Set it under a coal loader to fill it" : "Crane it onto a fuel bay by the coal feeder"); }
        c.state = state; if (hint[0]) c.hint = hint; ml->Card(&c); return true;
    }
    if (MakeCard(me, acts || mine() >= 1, take, &c, state, sizeof state, hint, sizeof hint, key, sizeof key)) { c.state = state; if (hint[0]) c.hint = hint; ml->Card(&c); return true; }
    if (StageCard(me, acts || mine() >= 1, take, &c, state, sizeof state, hint, sizeof hint, key, sizeof key)) { c.state = state; if (hint[0]) c.hint = hint; ml->Card(&c); return true; }
    if (QuarryCard(me, acts, host, take, &c, state, sizeof state, hint, sizeof hint, key, sizeof key)) { c.state = state; if (hint[0]) c.hint = hint; ml->Card(&c); return true; }
    AcquireSRWLockShared(&askLock); bool shown = false;
    for (auto& f : bunkers) {
        const Bunker& b = f.second; double l[3]; Local(b.at, b.yaw, me, l); if (fabs(l[0]) > (b.big ? 12 : 8) || fabs(l[2]) > (b.big ? 13 : 9) || fabs(l[1]) > 6) continue;
        c.title = b.big ? "Haul truck tip" : b.rock ? "Conveyor feed" : "Fuel bunker"; c.state = state; shown = true;
        if (!acts) snprintf(state, sizeof state, "The host's game looks after the ground here");
        else if (!b.heard) snprintf(state, sizeof state, b.silent > 15 ? "Its script does not answer: use coal boxes" : "Looking at the ground");
        else if (b.rock) { snprintf(state, sizeof state, b.m3 < 0.05 ? "Empty. Tip anything between the walls" : "%.0f m3 to carry", b.m3); if (b.ends && !b.linked) snprintf(hint, sizeof hint, "Slow: link conveyor sections from a yellow chute to the stacker"); else snprintf(hint, sizeof hint, b.ends ? b.crusher ? "Through the crusher, to %d machine%s" : "To %d machine%s" : b.stopped.empty() ? "No running stacker or press in reach" : "", b.ends, b.ends == 1 ? "" : "s"); if (!b.ends && !b.stopped.empty()) { snprintf(hint, sizeof hint, "%s", b.stopped.c_str()); hint[0] = (char)toupper((unsigned char)hint[0]); } }
        else { snprintf(state, sizeof state, "%.0f m3 to burn: about %.0f minutes at full power", b.m3, b.energy / STEAM_MW); if (b.other > 0.5) snprintf(hint, sizeof hint, "%.0f m3 of %s on top does not burn", b.other, b.waste.c_str()); else snprintf(hint, sizeof hint, "Tip duff or topsoil between the walls"); }
        break;
    }
    ReleaseSRWLockShared(&askLock);
    if (!shown) for (auto& f : chippers) {
        Chipper& q = f.second; double l[3]; Local(q.at, q.yaw, me, l); if (l[0] < -7 || l[0] > 13 || fabs(l[2]) > 12 || fabs(l[1]) > 6) continue;
        c.title = "Log processor"; c.state = state; shown = true; ml->KeyName(MOD, "take", key, sizeof key);
        if (!acts) { snprintf(state, sizeof state, "The host runs the log processor"); break; }
        if (q.stage != C_IDLE) snprintf(state, sizeof state, "Working. Keep out of the lane");
        else if (!q.ready) snprintf(state, sizeof state, "Needs its machine bolted on, and power from a wooden line pole");
        else if (!q.heard) snprintf(state, sizeof state, "Looking at the lane");
        else if (q.chips > 0.05) snprintf(state, sizeof state, "%.1f m3 of wood on its belt", q.chips);
        else if (q.before < 3) snprintf(state, sizeof state, "The lane is empty. Drag a felled tree in");
        else snprintf(state, sizeof state, "Log in the lane: about %.0f m3 of wood", q.before * CHIPS);
        if (!q.note.empty()) snprintf(hint, sizeof hint, "%s", q.note.c_str()); else snprintf(hint, sizeof hint, "The wood fires a power station within 80 m, or is sold for $%.0f a m3", WOOD_PRICE);
        if (acts && q.stage == C_IDLE && q.ready && q.before >= 3) {
            c.keys = 1; c.key[0] = key; c.what[0] = "Cut it up";
            if (take) { AcquireSRWLockExclusive(&askLock); q.stage = C_PEOPLE; q.pass = 1; q.wait_ = 1; q.note.clear(); Ask a = { 0, 6, 0, 0, 3.4, 9.5, 0, true, q.at[0], q.at[2] }; put(f.first, 200, a); ReleaseSRWLockExclusive(&askLock); }
        }
        break;
    }
    if (!shown) for (auto& q : nodes) if (light(q) && flat(q.at, me) < 3.5) {
        c.title = !strcmp(q.user->id, "stl_mast") ? "Light mast" : "Street light"; c.state = state; shown = true; snprintf(state, sizeof state, !q.wired ? "Not wired: set a wooden line pole within 40 m" : lightsOff ? "Switched off" : q.on ? "On" : "No power on its line");
        if (acts) { ml->KeyName(MOD, "take", key, sizeof key); c.keys = 1; c.key[0] = key; c.what[0] = lightsOff ? "All lights on" : "All lights off"; if (take) { lightsOff = !lightsOff; ml->SetSetting(MOD, "lights", lightsOff ? "off" : "on"); } } break; }
    if (!shown) for (auto& q : nodes) if (q.kind == K_HYDRO && flat(q.at, me) < 6) {
        c.title = "Hydro turbine"; c.state = state; shown = true; if (q.mw > 0) snprintf(state, sizeof state, "%.1f MW from %.0f m of drop, %.0f%% of the flow it could take", q.mw, q.drop, q.flow * 100); else snprintf(state, sizeof state, "No water. See what needs attention"); if (q.flow < 0.99) snprintf(hint, sizeof hint, "Deeper water at the intake gives more"); break; }
    if (!shown) for (auto& q : nodes) if (q.kind == K_WHEEL && flat(q.at, me) < 5) {
        c.title = "Water wheel"; c.state = state; shown = true; if (q.mw > 0.005) snprintf(state, sizeof state, "Turning: %.2f of %.1f MW", q.mw, WHEEL_MW); else snprintf(state, sizeof state, "Hangs dry. The blue edge of its base goes over the water");
        if (!q.wired) snprintf(hint, sizeof hint, "Not wired: set a wooden line pole within 40 m"); else if (q.mw > 0.005 && q.flow < 0.99) snprintf(hint, sizeof hint, "Full power from 0.4 m of water"); break; }
    if (!shown && ScaleCard(me, &c.title, state, sizeof state, hint, sizeof hint)) { c.state = state; shown = true; }
    if (!shown) for (auto& f : intakes) {
        const Intake& q = f.second; if (flat(q.at, me) > 6) continue;
        c.title = "River intake"; c.state = state; shown = true; if (!q.known) snprintf(state, sizeof state, "Looking for water"); else if (q.depth < 0.08) snprintf(state, sizeof state, "Dry: no water in front of its rack"); else snprintf(state, sizeof state, "Water %.1f m deep at the rack. Best from 0.8 m", q.depth); break; }
    if (shown) { if (hint[0]) c.hint = hint; ml->Card(&c); return true; }
    for (const Station& t : stations) {
        double l[3]; Local(t.at, t.yaw, me, l); if (fabs(l[0]) > 17 || fabs(l[2]) > 11 || fabs(l[1]) > 25) continue;
        Heat& h = heats[t.name]; c.title = "Power station"; c.state = state;
        if (!t.missing.empty()) snprintf(state, sizeof state, "Still to bolt: %s", t.missing.c_str());
        else {
            if (t.coal <= 1e-6 && t.pile < 1 && h.hopper < 0.01 && host) snprintf(state, sizeof state, "No fuel. Tip duff or topsoil in a fuel bunker within 20 m of the hopper");
            else snprintf(state, sizeof state, "%sSteam %.0f%%, making %.1f of %.3g MW", h.stop ? "Shut down. " : "", h.heat * 100, t.load, STEAM_MW * (t.water ? 1 : 0.5));
            if (!t.water) snprintf(hint, sizeof hint, "Half power without a running pump station within 80 m");
            else if (host && t.minutes > 0.05) snprintf(hint, sizeof hint, "Fuel for about %.0f minutes at this load", t.minutes);
            if (acts) {
                ml->KeyName(MOD, "take", key, sizeof key); c.keys = 1; c.key[0] = key; c.what[0] = h.stop ? "Light the boiler" : "Shut it down";
                if (take) { h.stop = !h.stop; ml->Toast(h.stop ? "Power station shutting down" : "Boiler lit: two minutes to full steam"); }
            }
        }
        if (hint[0]) c.hint = hint; ml->Card(&c); return true;
    }
    return false;
}

// ---- placing: a footing in hand turns to face the last one of its class, and a card says how far things are
static int footOf(const char* id) { return !strcmp(id, "stl_gpole_f") ? 0 : !strcmp(id, "stl_mpole_f") ? 1 : !strcmp(id, "stl_tfoot") ? 2 : -1; }
static SBPlaced hand_[2048];
static int Face(uintptr_t site, uintptr_t machine, const char* building, double at[3], float* yaw, uintptr_t* with) {
    const int v = building ? footOf(building) : -1; if (v < 0) return 0;
    int n = SB_AllPlaced(site, hand_, 2048); if (n > 2048) n = 2048;
    int best = -1; double d = SPAN[v]; for (int i = 0; i < n; i++) if (!hand_[i].moving && hand_[i].machine != machine && !strcmp(hand_[i].id, building)) { const double x = flat(hand_[i].at, at); if (x > 2.5 && x <= d) d = x, best = i; }
    if (best < 0) return 0;
    *yaw = (float)atan2(at[0] - hand_[best].at[0], at[2] - hand_[best].at[2]); if (with) *with = 0;      // the arms stand across the line
    return 1;
}
static void InHand(uintptr_t site) {
    static const struct { const char* id; int volts; const char* name; } NEEDS[] = { { "stl_office", 7, "Grid office" }, { "stl_sol_f", 1, "Solar footing" }, { "stl_b_genset", 1, "Generator base" }, { "stl_b_pump", 1, "Pump station base" },
        { "stl_b_winder", 1, "Winder base" }, { "stl_load_f", 1, "Coal loader" }, { "stl_chip_f", 1, "Log processor" }, { "stl_stk_f", 1, "Stacker" }, { "stl_cv12", 1, "Conveyor section" }, { "stl_cv6", 1, "Conveyor section" }, { "stl_cv24", 1, "Conveyor section" }, { "stl_cvr", 1, "Ramp conveyor" }, { "stl_sort_f", 1, "Sorting station" }, { "stl_sell_f", 1, "Sales silo" }, { "stl_mill_f", 1, "Steelworks" }, { "stl_fab_f", 1, "Workshop" }, { "stl_cast_f", 1, "Precast plant" }, { "stl_scr_f", 1, "Scale board" }, { "stl_sig_f", 1, "Loader signal" }, { "stl_msg_f", 1, "Message board" }, { "stl_dsp_f", 1, "Dispatch board" }, { "stl_shf_f", 1, "Shift board" }, { "stl_lo_f", 1, "Loadout bin" }, { "stl_lo2_f", 1, "Large loadout bin" }, { "stl_wheel_f", 1, "Water wheel" }, { "stl_stkb_f", 1, "Large stacker" }, { "stl_well_f", 1, "Oil well pad" }, { "stl_oref_f", 1, "Refinery" }, { "stl_orack_f", 1, "Loading rack" }, { "stl_odep_f", 1, "Fuel depot" }, { "stl_oburn_f", 1, "Oil burner" }, { "stl_pfoot", 1, "Plant tower" }, { "stl_mfoot", 1, "Conveyor footing" }, { "stl_wfoot", 2, "Wind turbine" }, { "stl_hyd_f", 2, "Powerhouse base" }, { "stl_tp_base", 4, "Power station" },
        { "stl_myard", 3, "Medium substation" }, { "stl_b_mtrafo", 3, "Medium transformer base" }, { "stl_yard", 6, "Switchyard" }, { "stl_b_trafo", 6, "Power transformer base" } };
    static const char* const POLE[3] = { "wooden pole", "medium pole", "tower" }; static const char* const FOOT[3] = { "Wooden line", "Medium line", "Tower line" };
    int n = SB_AllPlaced(site, all, 2048), at = -1; if (n > 2048) n = 2048; placedN = std::max(0, n);
    for (int i = 0; i < n; i++) if (all[i].moving) { if (at >= 0) return; at = i; }     // one thing in hand, not a whole yard
    if (at < 0) return;
    static char state[112]; MLCard c; memset(&c, 0, sizeof c); state[0] = 0; const int foot = footOf(all[at].id);
    auto near_ = [&](int v, const double* from) { static const char* const F[3] = { "stl_gpole_f", "stl_mpole_f", "stl_tfoot" }; double d = 1e9; for (int i = 0; i < n; i++) if (i != at && !all[i].moving && !strcmp(all[i].id, F[v])) d = std::min(d, flat(all[i].at, from)); return d; };
    if (foot >= 0) {
        const double d = near_(foot, all[at].at); c.title = FOOT[foot];
        if (d > 1e8) snprintf(state, sizeof state, "The first of its line. The next at most %.0f m off", SPAN[foot]);
        else snprintf(state, sizeof state, d <= SPAN[foot] ? "%.0f m from the last one, %.0f m at most" : "Too far: %.0f m from the last one, %.0f m at most", d, SPAN[foot]);
    } else for (auto& q : NEEDS) if (!strcmp(q.id, all[at].id)) {
        c.title = q.name; const bool yard = !strncmp(q.id, "stl_yard", 8), small = !strcmp(q.id, "stl_myard"); std::string say_;
        for (int v = 2; v >= 0; v--) if (q.volts >> v & 1) {
            double p[3] = { 0, 0, 0 }, w[3]; if (yard) p[0] = v == 2 ? 7.4 : -6.2; if (small) p[0] = v == 1 ? 4.2 : -3.7; SB_World(all[at].at, all[at].yaw, p, w);
            const double d = near_(v, w); char b[64]; if (d > 1e8) { if (q.volts == 7 || q.volts == 6) continue; snprintf(b, sizeof b, "no %s yet", POLE[v]); } else snprintf(b, sizeof b, "%s %.0f m%s", POLE[v], d, d <= DROP ? "" : " (too far)");
            say_ += (say_.empty() ? "" : ", ") + std::string(b);
        }
        if (say_.empty()) say_ = "no line yet";
        say_[0] = (char)toupper(say_[0]); snprintf(state, sizeof state, "%s. Each %.0f m at most", say_.c_str(), DROP);
    }
    if (!c.title) return;
    static char oil_[96]; oil_[0] = 0; const char* id_ = all[at].id;
    if (!strcmp(id_, "stl_well_f")) { OilKnown(all[at].at[0], all[at].at[2], oil_, sizeof oil_); padUntil = GetTickCount() + 1500; }
    if (!strcmp(id_, "stl_odep_f")) snprintf(oil_, sizeof oil_, "Here it pays $%.0f for crude, $%.0f for fuel", OILPRICE[1] * far1(all[at].at, 1), OILPRICE[2] * far1(all[at].at, 2));
    if (oil_[0]) c.hint = oil_;
    c.state = state; if (foot >= 0) c.hint = "With snapping on, it turns to face the line";
    ml->Card(&c);
}

static bool anyBulk;
static void AddRows() {                                        // the rows of the add-ons, after our own (addon.h)
    AddonsLoad(); for (auto& a : addons) {
        for (auto& p : a.places) { PLACES.push_back({ keepText(p.piece), keepText(p.on), { p.at[0], p.at[1], p.at[2] }, p.turn }); if (!ours(p.on.c_str())) alienHosts.insert(p.on); }
        for (auto& m : a.machines) { User u; memset(&u, 0, sizeof u); u.id = keepText(m.id); u.what = keepText(m.title); u.mw = m.uses; u.makes = m.makes; u.pay = m.pay; u.volt = m.volt; u.waits = m.waits; u.sound = keepText(m.sound); u.loud = m.loud; memcpy(u.cable, m.cable, sizeof u.cable); bool twice = false; for (auto& q : USERS) twice |= !strcmp(q.id, u.id); if (!twice) USERS.push_back(u); if (!ours(u.id)) alienHosts.insert(m.id); } }      // the last: a machine that needs no bolts
}
#include "hear.h"
#include "api.h"
// the beam shear's script says where its jaws close; the kit's code answers what is in them
static int LuaShear(void* L) {
    const MLLuau* l = ml->luau; double at[3], a[3]; for (int k = 0; k < 3; k++) at[k] = l->checknumber(L, 1 + k), a[k] = l->checknumber(L, 4 + k); static int (*f)(const double*, const double*, char*, int, char*, int, double*); if (!f) f = (int (*)(const double*, const double*, char*, int, char*, int, double*))kit_("STL_ShearV1");
    char text[128] = "", name[96] = ""; double pay = 0; int r = 0; if (f && std::isfinite(at[0] + at[1] + at[2] + a[0] + a[1] + a[2])) r = f(at, a, text, sizeof text, name, sizeof name, &pay); l->pushnumber(L, r); l->pushstring(L, text); l->pushstring(L, name); l->pushnumber(L, pay); return 4;
}
// and the scrap magnet's where its face is, and whether it is live. What it holds comes back as words
static int LuaMagnet(void* L) {
    const MLLuau* l = ml->luau; double at[3], d[3]; for (int k = 0; k < 3; k++) at[k] = l->checknumber(L, 1 + k), d[k] = l->checknumber(L, 4 + k); const double live = l->checknumber(L, 7); static int (*f)(const double*, const double*, int, char*, int); if (!f) f = (int (*)(const double*, const double*, int, char*, int))kit_("STL_MagnetV1");
    char text[128] = ""; if (f && std::isfinite(at[0] + at[1] + at[2] + d[0] + d[1] + d[2])) f(at, d, live > .5, text, sizeof text); l->pushstring(L, text); return 1;
}
static void OnTick(uintptr_t site) {
    static uintptr_t lastSite; static DWORD began, last, surveyed, banked, kept; static double earned, since;
    const DWORD now = GetTickCount();
    if (site != lastSite) { lastSite = site; began = last = now; surveyed = banked = 0; earned = 0; doneMask = orderLevels = 0; logsDone = gravelDone = 0; orderOn = -1; memset(rest, 0, sizeof rest); coal.clear(); heats.clear(); savedAt.clear(); stations.clear(); reach.clear(); filling.clear(); bunkers.clear(); chippers.clear(); intakes.clear(); { AcquireSRWLockExclusive(&drawLock); movers.clear(); frames.clear(); moverCells.clear(); frameCells.clear(); lean.clear(); ReleaseSRWLockExclusive(&drawLock); } stand.clear(); ends_.clear(); link_.Reset(); shared = false; jointOf.clear(); wanted.clear(); metEnd.clear(); jointPts.clear(); adopt = LongGet(ml, MOD, "pipe_joints").empty(); RecallSorters(); RecallFlags(); silos.clear(); shaftRate.clear(); minedDone = 0; plants.clear(); RecallReady(); known_.clear(); steelMade = partsMade = 0; wheelDepth.clear(); loadsWeighed = tonnesWeighed = loadsExact = 0; ClosePanel(); busy_.clear(); worked.clear(); dev.clear(); devAt.clear(); devKind.clear(); signs.clear(); places.clear(); devDirty = false; bins.clear(); bulks.clear(); homeOf.clear(); gives.clear(); lentTries = 0; lentWas = "?"; { AcquireSRWLockExclusive(&scaleLock); pours.clear(); ReleaseSRWLockExclusive(&scaleLock); } shiftLoads = shiftTonnes = shiftM3 = shiftUsd = 0; { AcquireSRWLockExclusive(&scaleLock); scales.clear(); ReleaseSRWLockExclusive(&scaleLock); } presses.clear(); coalMade = 0; stores.clear(); drilled.clear(); refinery.clear(); oilSays.clear(); gaugeOf.clear(); flameOn.clear(); drilling.clear(); oilCash = oilRate = oilSold = oilTrucked = fuelMade = oilFired = oilMW = 0; pumping = 0; told.clear(); numbers.clear(); due.clear(); carrying.clear(); stacking.clear(); gone.clear(); asks.clear(); asked.clear(); bill = 0; since = 0; kept = now; officeKnown = false; memset(metSince, 0, sizeof metSince); now_ = Totals(); nodes.clear(); lines.clear(); drops.clear(); rows.clear(); problems.clear(); built.clear(); }
    const DWORD dt = std::min<DWORD>(now - last, 250); last = now;      // a pause earns nothing
    int player = 0; const bool host = !(ml->version >= 5 && ml->Session && ml->Session(&player) && player != 0);
    static double office[3]; static bool haveOffice; since += dt / 1000.0; isHost = host; shared = !host && link_.Guest_();
    SoundTick(site, now);
    for (auto& t : link_.notes) ml->Toast(t.c_str()); link_.notes.clear();
    TakeShots(host);
    if (host) { static Table T; static DWORD made; if (!link_.guests.empty() && now - made >= 300) { made = now; T.clear(); HostTable(T, doneMask); } if (!link_.asks.empty()) { HearGuests(); made = 0; } link_.Host(T, &mayOf, 300); }
    if (shared) { static unsigned had; const unsigned h = Link::hash(link_.view); if (h != had) { had = h; surveyed = 0; } }      // something changed there: look again now
    if (!coal.empty() || !stores.empty() || !bulks.empty() || anyBulk) {                                       // boxes ride on trucks: where they are now
        static std::map<std::string, std::vector<double>> before; std::vector<Box> b; int n = SB_AllPlaced(site, all, 2048); placedN = std::min(2048, std::max(0, n)); if (n > 2048) n = 2048;
        for (int i = 0; i < n; i++) if (fuelThing(all[i].id) || !strcmp(all[i].id, "stl_ocan") || !strcmp(all[i].id, "stl_bbox")) {
            Box x; x.can = !strcmp(all[i].id, "stl_ocan"); x.name = all[i].name; x.wood = strcmp(all[i].id, "stl_fuel") != 0; memcpy(x.at, all[i].at, sizeof x.at); x.level = host || shared ? level_(i) : 1; if (all[i].id[4] == 'b') { x.wood = false; auto q = bulks.find(x.name); x.level = q == bulks.end() ? 0 : std::min(1.0, q->second.m3 / BULK_M3); x.heap = q == bulks.end() ? 0 : heapOf(q->second.what); if (q != bulks.end() && !host) memcpy(q->second.at, x.at, sizeof x.at); } std::vector<double>& o = before[all[i].name];
            x.speed = o.size() == 3 && dt ? std::min(40.0, sqrt((o[0] - x.at[0]) * (o[0] - x.at[0]) + (o[1] - x.at[1]) * (o[1] - x.at[1]) + (o[2] - x.at[2]) * (o[2] - x.at[2])) * 1000 / dt) : 0; o.assign(x.at, x.at + 3); b.push_back(x);
        }
        AcquireSRWLockExclusive(&drawLock); boxes_.swap(b); BoxMap(); ReleaseSRWLockExclusive(&drawLock);
    } else if (!boxes_.empty()) { AcquireSRWLockExclusive(&drawLock); boxes_.clear(); BoxMap(); ReleaseSRWLockExclusive(&drawLock); }
    PlanLight();
    laySite = site; if (host) ShutInTime(site), LayoutTick(site, now), PlaceTick(site);
    if (!surveyed || now - surveyed >= 1000) {
        meterDoing = "(survey)";
        surveyed = now ? now : 1;
        int n = SB_AllPlaced(site, all, 2048); if (n < 0) return; if (n > 2048) n = 2048; meterPieces = n; OptiTell(n, "site");
        std::vector<std::vector<double>> pumps; for (auto& q : nodes) if (q.user && q.on && !strcmp(q.user->id, "stl_pump")) pumps.push_back({ q.at[0], q.at[2] });
        for (auto& c : carrying) c.second.second -= since; ran.clear();
        for (auto& q : nodes) if (q.user && q.on) { const char* u = q.user->id; const int k = !strcmp(u, "stl_winder") ? 7 : !strcmp(u, "stl_sort") ? 5 : !strcmp(u, "stl_sell") ? 6 : !strcmp(u, "stl_mill") ? 8 : !strcmp(u, "stl_cast") ? 9 : !strcmp(u, "stl_fab") ? 10 : loLegs(u) ? binHost(q.name) ? 11 : -1 : conveyor(q) ? 0 : stacks(q.user) ? !strcmp(u, "stl_stkb") && fillsTrucks(q.name) ? 11 : 1 : !strcmp(u, "stl_crusher") ? 2 : !strcmp(u, "stl_screen") ? 3 : !strcmp(u, "stl_press") ? 4 : -1; if (k >= 0) ran.push_back(Ran{ q.name, { q.at[0], q.at[1], q.at[2] }, q.yaw, k, !strcmp(u, "stl_stkb") }); }
        for (auto& s : stand) if (!strcmp(s.id, "stl_bin")) ran.push_back(Ran{ s.name, { s.at[0], s.at[1], s.at[2] }, s.yaw, 11, false });      // those that ran a second ago; a surge bin needs no power
        const double sec = std::min(5.0, since); since = 0;
        { char v[16] = ""; ml->Setting(MOD, "lights", v, sizeof v); lightsOff = !strcmp(v, "off"); v[0] = 0; ml->Setting(MOD, "buy_coal", v, sizeof v); buyCoal = !strcmp(v, "yes"); isHost = host; v[0] = 0; ml->Setting(MOD, "prospecting", v, sizeof v); prospecting = strcmp(v, "no") != 0; v[0] = 0; ml->Setting(MOD, "contracts", v, sizeof v); contracts_ = strcmp(v, "no") != 0 && !apiHeld(); anyBulk = false; for (int i = 0; i < n; i++) anyBulk |= !strcmp(all[i].id, "stl_bbox"); }
        windNow = Wind(); Meet(n); if (shared) TakeTable(link_.view, &doneMask); if (host) MeetOil(n); Roofs(n); Survey(n, host); Gates(n); if (host) Scales(); Devs(n); { double m_[3]; const bool k_ = ml->PlayerPos(site, m_); Plans(n, k_ ? m_ : 0); Stages(n, k_ ? m_ : 0); } if (now - began > 15000 && adopt) { adopt = false; if (host) KeepJoints(); } if (host) { Dig(n, sec); Quarry(sec); Make(n, sec); Bulk(n, sec); Pours(site, n); Shift(sec); Taken(n, now - began < 20000); River(n, sec); Wheels(n, sec); Dispatch(); } DeckAt(n); Fire(n, sec, pumps); Share(); { bool any = false; for (auto& q : link_.guests) any |= q.second.on; if (host && !any) JointWrench(site, n, now); } if (host) { Chip(site, n, sec); Oil(n, sec); Burn(n, sec); Busy(); } Picture(); Movers();
        {   static std::string was_; std::string now__; for (auto& p : problems) now__ += "; " + p;
            static DWORD said_; if (now__ != was_ && now - began > 8000 && (!said_ || now - said_ > 60000)) { said_ = now; was_ = now__; ml->Log(MOD, "making %.1f MW, using %.1f, selling %.1f of %.0f, $%.0f a minute; %zu spans, %zu cables%.600s", now_.wind + now_.solar + now_.hydro + now_.steam + now_.genset + now_.other, now_.used, now_.sold, lineSells, now_.perMin, lines.size(), drops.size(), now__.c_str()); }
        }
        Api(n); Hums(n);
        haveOffice = false; for (auto& q : nodes) if (q.kind == K_OFFICE) { memcpy(office, q.at, sizeof office); haveOffice = true; break; }
        if (haveOffice) {
            const double at[2] = { office[0], office[2] };
            if (!officeKnown) { doneMask = Load("done", at); orderLevels = Load("orders", at); logsDone = std::max(logsDone, (double)Load("logs", at)); gravelDone = std::max(gravelDone, (double)Load("gravel", at)); minedDone = std::max(minedDone, (double)Load("mined", at)); steelMade = std::max(steelMade, (double)Load("steel_made", at)); partsMade = std::max(partsMade, (double)Load("parts_made", at)); loadsWeighed = std::max(loadsWeighed, (double)Load("loads_weighed", at)); loadsExact = std::max(loadsExact, (double)Load("loads_exact", at)); tonnesWeighed = std::max(tonnesWeighed, (double)Load("tonnes_weighed", at)); oilSold = std::max(oilSold, (double)Load("oil_sold", at)); oilTrucked = std::max(oilTrucked, (double)Load("oil_trucked", at)); fuelMade = std::max(fuelMade, (double)Load("fuel_made", at)); coalMade = std::max(coalMade, (double)Load("coal_made", at)); officeKnown = true; memcpy(officeAt, at, sizeof at); }
            else if (hypot(at[0] - officeAt[0], at[1] - officeAt[1]) > 1) { doneMask |= Load("done", at); if (host) { Save("done", officeAt, at, doneMask); Save("orders", officeAt, at, orderLevels); } memcpy(officeAt, at, sizeof at); }
        }
        if (host && haveOffice && now - began > 10000) for (const Client& cl : CLIENTS) {
            const int k = jobOf(cl); if (k < 0) continue;
            if (!met(k)) { metSince[k] = 0; continue; }
            if (!metSince[k]) { metSince[k] = now; continue; }
            if (now - metSince[k] < 8000) continue;
            double* m = Account(site); if (!m) break;
            *m += CONTRACTS[k].pay; shiftUsd += CONTRACTS[k].pay; doneMask |= 1ull << k; Save("done", NULL, officeAt, doneMask);
            char b[96]; snprintf(b, sizeof b, "Contract done: %s, +$%d", CONTRACTS[k].name, CONTRACTS[k].pay); ml->Toast(b); ml->Log(MOD, "%s", b);
            break;                                              // one at a time, so each is seen
        }
    }
    // writing the settings file takes the loader some ms: half a second away from the survey, and one list at a time
    if (host && now - surveyed > 400 && now - surveyed < 950 && (devDirty || now - kept > 3000)) {
        meterDoing = "(saving)"; if (devDirty) KeepDevs();
        else { static int turn_; kept = now; const int n = std::min(2048, SB_AllPlaced(site, all, 2048)); if (n >= 0) switch (turn_++ % 5) { case 0: KeepAll(n); break; case 1: KeepOil(n); break; case 2: KeepPlants(); break; case 3: KeepBulk(); break; default: if (!adopt) KeepJoints(); } }
    }
    if (host && haveOffice && now - began > 10000) {
        char v[16] = ""; ml->Setting(MOD, "pay", v, sizeof v); double pc = atof(v); if (!(pc >= 0 && pc <= 1000)) pc = 100;
        RunOrder(site, dt / 1000.0);
        const double before_ = earned; earned += now_.perMin * (now_.perMin > 0 ? pc / 100 : 1) * dt / 60000.0;
        earned += oilCash * pc / 100; oilCash = 0; earned -= bill; bill = 0; shiftUsd += earned - before_;
        if (now - banked > 5000) {
            banked = now;
            if (fabs(earned) >= 1) if (double* m = Account(site)) { if (earned < 0) earned = -std::min(-earned, std::max(0.0, *m)); *m += earned; earned = 0; }
        }
    }
    if (!haveOffice) oilCash = 0;
    const bool next = ml->KeyPressed(MOD, "next") != 0, back = ml->KeyPressed(MOD, "back") != 0, take = ml->KeyPressed(MOD, "take") != 0;
    double me[3]; static int magnet; static bool faced;
    if (magnet++ % 300 == 0 && SB_Magnet(Face) && !faced) { faced = true; ml->Log(MOD, "footings turn to face their line"); }
    const bool menu_ = ml->KeyPressed(MOD, "menu") != 0;
    if (SB_Building()) { ClosePanel(); InHand(site); return; }
    if (!ml->PlayerPos(site, me)) { static double no_[3]; if (!(player != 0 && now - began > 5000 && MenuTick(menu_ && !KeysQuiet(now), no_, now))) ClosePanel(); return; }      // a guest whose place the loader does not know can still set the sound
    memcpy(eye_, me, sizeof eye_); const bool bolt = ml->KeyPressed(MOD, "bolt") != 0;
    if (MenuTick(menu_ && !KeysQuiet(now), me, now) || KeysQuiet(now)) return;
    const bool showing = (haveOffice && flat(me, office) < 6) || (cardUntil && (int)(cardUntil - now) > 0);
    if ((panel.open || !(showing || next || back)) && DevCard(site, me, take, now)) return;
    if (next || back) { if (showing) page += next ? 1 : -1; else page = 0; cardUntil = now + 12000; }
    if (showing || next || back) {
        const int k = Card(host);
        if (take && k >= 0 && host) {
            cardUntil = now + 12000;
            if (k == orderOn) { orderOn = -1; rest[k] = 60; ml->Toast("Order dropped"); }
            else { orderOn = k; orderDone = 0; orderLeft = ORDERS[k].minutes[level(k)] * 180.0; ml->Toast("Order taken"); }
        }
        return;
    }
    page = 0;
    if (JointCard(me, bolt)) return;
    if (Beside(me, host, take)) return;
    double best = 7; const Node* q = NULL;
    for (auto& k : nodes) if (k.kind != K_LINE && !k.paid) { const double d = flat(me, k.at); if (d < best) best = d, q = &k; }
    if (!q) return;
    MLCard c; memset(&c, 0, sizeof c); c.title = q->user ? q->user->what : q->gen ? q->gen->what : "Power"; static char need_[96]; if (q->user && q->wired && !q->on) { snprintf(need_, sizeof need_, "Stands still: not enough power on its line. It needs %.3g MW", q->user->mw); c.hint = "Add a generator, or join its line to a stronger one"; } c.state = q->user && q->wired && !q->on ? need_ : q->wired ? "Wired, but its line does not reach the grid office" : q->kind == K_TRAFO ? "Needs a tower and a medium or wooden pole, each within 40 m" : q->kind == K_MTRAFO ? "Needs a medium pole and a wooden pole, each within 40 m" : yardKind(q->kind) ? "Needs its transformer within 25 m and its line within 40 m" : q->kind == K_OFFICE ? "No line within 40 m" : voltOf(q->kind) == 2 ? "Not wired: set a tower within 40 m" : voltOf(q->kind) ? "Not wired: set a medium line pole within 40 m" : q->kind == K_SWGEAR ? "Needs a transformer within 25 m and a pole within 40 m" : q->kind == K_BUSBAR ? "Needs a transformer within 25 m and a tower within 40 m" : "Not wired: set a line pole within 40 m";
    ml->Card(&c);
}
static void OnTickTimed(uintptr_t site) { MeterTick(site, "machines, power and sound", OnTick); }
static void OnDrawTimed(uintptr_t object, uint8_t* item) { MeterDraw([&] { OnDraw(object, item); }); }
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {
    if (why != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(h);
    if (!(ml = MLBind())) return TRUE;
    if (ml->version >= 4 && ml->luau) { ml->LuauFunction(MOD, "stl_grid", "ask", &LuaAsk); ml->LuauFunction(MOD, "stl_grid", "note", &LuaNote); ml->LuauFunction(MOD, "stl_grid", "tell", &LuaTell); ml->LuauFunction(MOD, "stl_grid", "weigh", &LuaWeigh); ml->LuauFunction(MOD, "stl_grid", "pour", &LuaPour); ml->LuauFunction(MOD, "stl_grid", "plan", &LuaPlan); ml->LuauFunction(MOD, "stl_grid", "shear", &LuaShear); ml->LuauFunction(MOD, "stl_grid", "magnet", &LuaMagnet); ml->LuauFunction(MOD, "stl_grid", "ground", &LuaGround); ml->LuauFunction(MOD, "stl_grid", "survey", &LuaSurvey); ml->LuauFunction(MOD, "stl_grid", "known", &LuaKnown); ml->LuauFunction(MOD, "stl_grid", "flag", &LuaFlag); ml->LuauFunction(MOD, "stl_grid", "order", &LuaOrder); ml->LuauFunction(MOD, "stl_grid", "place", &LuaPlace); ml->LuauFunction(MOD, "stl_grid", "sent", &LuaSent); ml->LuauFunction(MOD, "stl_grid", "sound", &LuaSound); ml->LuauFunction(MOD, "stl_grid", "loop", &LuaLoop); ml->LuauFunction(MOD, "stl_grid", "run", &LuaRun); ml->LuauFunction(MOD, "stl_grid", "running", &LuaRunning); ml->LuauFunction(MOD, "stl_grid", "bolted", &LuaBolted); ml->LuauFunction(MOD, "stl_grid", "count", &LuaCount); ml->LuauFunction(MOD, "stl_grid", "find", &LuaFind); ml->LuauFunction(MOD, "stl_grid", "map", &LuaMap); ml->LuauFunction(MOD, "stl_grid", "store", &LuaStore); }
    else ml->Log(MOD, "no extended Luau: fuel bunkers are off, coal boxes work");
    AddRows();
    link_.Start(ml, MOD, 5394002);
    ml->Log(MOD, ml->Subscribe(MOD, ML_TICK, (void*)&OnTickTimed) ? "ready" : "the tick event is not available");
    if (!ml->Subscribe(MOD, ML_DRAW_ITEM, (void*)&OnDrawTimed)) ml->Log(MOD, "no draw_item event: no cables are drawn");
    if (!ml->Subscribe(MOD, ML_FRAME, (void*)&OnFrame)) ml->Log(MOD, "no frame event: boards are set with the key alone");
    return TRUE;
}
