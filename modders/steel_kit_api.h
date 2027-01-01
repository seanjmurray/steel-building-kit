// Steel Building Kit and Grid, for other mods. Version 1, from release 1.2.
// Copy this one file into your project: it needs only <windows.h>. Nothing to link; it finds our DLLs at run time and answers "not there" without them.
//
//     #include "steel_kit_api.h"
//     SteelKit kit;                                   // keep one; it looks for the DLLs by itself
//     if (kit.grid()) { ... }
//
// The rules we keep, so that your mod goes on working:
//   - a function with V1 in its name never changes. If something has to differ there will be a V2 beside it
//   - piece ids (stl_...) that were ever released are never renamed, removed or moved to another folder
// Call it from the game's tick, on the host or in solo play. Everything is refreshed once a second, so asking more often gains nothing.
// Places are in metres. A piece at (x, y, z) turned by yaw has its own point (px, py, pz) at
//     x + px * cos(yaw) + pz * sin(yaw),   y + py,   z - px * sin(yaw) + pz * cos(yaw)          the same as SB_PlacedV1 of CZ Site Build
#pragma once
#include <windows.h>
#include <string.h>
extern "C" {
// ---- buildings: every design of the site plan board, as numbers. "Set" is the text a plan board keeps, see plan_text() below
struct STLPlanV1 { char title[64], pour[96], heaviest[48]; int pieces, steps; double price, concrete_m3, heaviest_kg, x0, x1, z0, z1; };      // x0..z1: its outline round the origin; pour: "" when it stands on ready-made foundations
struct STLPlanPieceV1 { char id[32], name[48]; double at[3], yaw; int step; double price, kg; int bolts; };      // at: from the plan's origin. bolts 0: a foundation, set down and done
struct STLBoardV1 { char name[96], set[64], title[64], next[96]; double at[3], yaw; int placed, pieces, standing; };      // a site plan board on the map. placed 1: its first foundation lies, so at and yaw are final
// ---- what runs
struct STLMachineV1 { char name[96], id[32], what[48], why[96]; double at[3], yaw; int running; };      // why: what it lacks, "" when it runs
struct STLEventV1 { unsigned number; char kind[24], who[96], what[48]; double amount; };
// ---- what is kept where: oil, fuel, coal and loose material. Since 1.2.25
struct STLStoreV1 { char name[96], id[32], what[32], unit[8]; double at[3], yaw, amount, most; };      // name, id: the piece. what: see STORES, "" when it is empty. unit: "m3", or "box" for coal. most: how much fits, 0 when there is no fixed limit
// ---- where a piece goes on another
struct STLPlaceV1 { char piece[32], host[32]; double at[3], yaw; int ends; };      // from the host. ends: how many ends (of a floor: edges) are bolted one by one
}
struct SteelKit {
    // stl_steel_code: bolts and places
    int (*Bolted)(const char* name) = 0;                       // STL_BoltedV1: 1 when every end of that placed piece is bolted
    int (*Ends)(const char* name, int* bolted, int* of) = 0;   // STL_EndsV1: 1 all, 0 some or none, -1 not a piece that is bolted
    int (*Place)(int k, STLPlaceV1* out) = 0;                  // STL_PlaceV1: k = 0, 1, 2 ... until it gives 0. All the ways pieces go together, more than 1,200, those of add-ons included
    // stl_grid_code: plans, totals, machines
    int (*Plan)(const char* set, STLPlanV1* out) = 0;          // STLG_PlanV1: 1 when drawn
    int (*PlanPiece)(const char* set, int k, STLPlanPieceV1* out) = 0;      // STLG_PlanPieceV1: k = 0 .. pieces - 1, in building order
    int (*PlanStep)(const char* set, int k, char* out, int n) = 0;          // STLG_PlanStepV1: "Columns, floor 1"
    int (*PlanCheck)(const char* set, const double at[3], double yaw, unsigned char* done, int most) = 0;      // STLG_PlanCheckV1: how many of its pieces stand there with every bolt in. done[k]: 0 missing, 1 stands loose, 2 finished
    int (*Board)(int k, STLBoardV1* out) = 0;                  // STLG_BoardV1: the plan boards on the map
    double (*Count)(const char* what) = 0;                     // STLG_CountV1: a total or a rate, see COUNTS below; -1 for a word it does not know
    int (*Machine)(int k, STLMachineV1* out) = 0;              // STLG_MachineV1: everything that needs power, and what add-ons make it with
    int (*Event)(unsigned after, STLEventV1* out) = 0;         // STLG_EventV1: the oldest event with a higher number than `after`; 0: none yet. The last 200 are kept. Begin with the number STLG_EventV1(~0u, &e) gives
    int (*Store)(int k, STLStoreV1* out) = 0;                  // STLG_StoreV1: k = 0, 1, 2 ... until it gives 0. Every tank, box, bin and hopper of the kit and what is in it. Check the pointer first: releases before 1.2.25 have none
    // ---- finished buildings. Since 1.2.46, check the pointer first. Takes pieces out of the building work, for a workshop, a shop, a house people work in
    int (*Guard)(const char* owner, const char* piece, int flags, int ms) = 0;       // STL_GuardV1: one piece, by the name SB_PlacedV1 of CZ Site Build gives. owner: your mod's id. flags: see GUARD. Lasts ms (at most 600000): call it again before that is over. ms -1: until you release it or another site opens. flags 0: released at once. 1 when noted
    int (*GuardBox)(const char* owner, const char* key, const double at[3], double yaw, const double half[3], int flags, int ms) = 0;      // STL_GuardBoxV1: every bolted piece whose middle is in this box. at: its middle, yaw: its turn, half: half its size in x, y, z. key: your own name for it
    int (*Guarded)(const char* piece) = 0;                                           // STL_GuardedV1: the flags on it now, from all mods together
    enum GUARD { NO_OUTLINE = 1, KEEP_BOLTS = 2, KEEP_STEEL = 4, FINISHED = 7 };      // 1: no light and no card, the bolt key passes it by. 2: nobody takes its bolts out, guests neither. 4: shear, charges and wrecking ball leave it alone
    void (*HoldContracts)(int ms) = 0;                         // STLG_HoldContractsV1: our own contracts stay hidden that long. Call it once a second with 5000 while you offer yours
    // COUNTS. Totals of this site, they only grow: "loads" trucks weighed on a scale, "tonnes" their weight, "truck_tonnes" filled at loadouts and stackers since the
    // game started, "steel" t made, "parts" made in workshop and precast plant, "gravel" m3 laid by stackers, "mined" m3 out of shafts, "logs" chipped, "oil" m3 sold, "oil_trucked" m3
    // to a depot, "fuel" m3 refined, "coal" full boxes set on fuel bays. Now: "mw_making", "mw_using", "mw_selling", "income" $ a minute.
    // Pieces that stand bolted: "piece:stl_m_col" and so on, those of add-ons too
    // STORES. what: "crude_oil", "fuel" (out of the refinery), "coal", or the material as the game calls it: "gravel", "sand", "rock", "dirt", "topsoil", "ironstone", "duff" ...
    //   stl_otank oil tank 100 m3, stl_ocan tank container 20 m3: crude oil or fuel, never both. A refinery and a depot keep nothing, they pass it on
    //   stl_fuel coal box: 1 box when full. stl_press coal press: its coal (3 boxes), gravel and crude_oil, three entries with the same name
    //   stl_bunker fuel bunker of a power station: "solid_fuel", what burns of the heap in it. stl_lo_l, stl_lo2_l, stl_bin, stl_stkb, stl_sell_f and stl_bbox: one entry for each material in it
    //   an empty tank, container or bin is listed too, with what = "" and amount 0
    // EVENTS. kind, amount, what: "truck_loaded" t, material; "scale_load" t, material; "box_loaded" t, material; "part_made" 1, piece id; "plan_finished" pieces, title.  who: the piece it happened at
    // for add-ons and other code: what a machine does, and sound. Check the pointer first, early 1.2 test builds have none: if (kit.Run) ...
    int (*Run)(const char* name, double share, int ms) = 0;    // STLG_RunV1: a [[machine]] of your steel_addon.toml works at 0 to 1 of its MW for the next ms. Say it again before they are over; after that it is 1 again, or 0 with waits = true. On the host
    int (*Sound)(const char* sound, const double at[3], double gain, int delay_ms) = 0;      // STLG_SoundV1: heard once, from there, in this player's game. See SOUNDS
    int (*Loop)(const char* key, const char* sound, const double at[3], double gain) = 0;    // STLG_LoopV1: goes on for as long as you call it, at least twice a second. key: your own name for it, so that it is one sound and not many
    int (*Addon)(int k, char* pack, int n) = 0;                // STL_AddonV1: the mods whose steel_addon.toml was read, k = 0, 1, 2 ... until it gives 0
    int (*Version)() = 0;                                      // STLG_VersionV1: 10221 for 1.2.21. Two digits each: ask for >= 10200
    // SOUNDS. Ours, by name: wrench done unbolt hook rope horn beep chime diesel steam crusher screen belt mill shop winder pump blades water pour hum flame corona
    // Yours: "your_mod/name" plays mods/your_mod/sounds/name.wav (16 bit PCM). gain 1 is as loud as ours; the player's volume setting and the distance do the rest
    bool kit() { look(); return Bolted != 0; }
    bool grid() { look(); return Plan != 0; }                  // false with 1.1 and older: Bolted alone works there
    // a building of the 8 m frame. bays 1..4, floors 1..3; ready_made: foundations to set down in place of a pour; cut: corners at 45 degrees (2 bays or more each way); small: bays of 4 m
    static void building(char out[64], int across, int deep, int floors, bool ready_made, bool walls, bool cut = false, bool small_bays = false) { wsprintfA(out, "0~%d~%d~%d~%d~%d~0~0~%d~%d", across, deep, floors, ready_made, walls, cut, small_bays); }
    // the 14 m hall, bays of 6 m, 1..8. machine: 0 none, 1 steelworks, 2 workshop, 3 coal press. hall(s, 3, 0, true, true) is a 14 x 18 m shop with an open front
    static void hall(char out[64], int bays, int machine, bool ready_made, bool walls) { wsprintfA(out, "1~%d~1~%d~%d~%d~0~0", bays, machine, ready_made, walls); }
    // a road bridge. spans 1..4 of length 0: 6, 1: 12, 2: 24 m
    static void bridge(char out[64], int spans, int length, bool narrow, bool rails) { wsprintfA(out, "2~%d~%d~%d~0~%d~0~0", spans, length, narrow, rails); }
private:
    DWORD tried = 0;
    static HMODULE dll(const wchar_t* a, const wchar_t* b) { HMODULE m = GetModuleHandleW(a); return m ? m : GetModuleHandleW(b); }
    template <class F> static void get(HMODULE m, const char* n, F& f) { f = m ? (F)(void*)GetProcAddress(m, n) : 0; }
    void look() {
        const DWORD now = GetTickCount(); if ((Bolted && Plan) || (tried && now - tried < 2000)) return; tried = now ? now : 1;
        HMODULE k = dll(L"stl_steel_code.dll", L"stl_steel_code.1.dll"), g = dll(L"stl_grid_code.dll", L"stl_grid_code.1.dll");
        get(k, "STL_BoltedV1", Bolted); get(k, "STL_EndsV1", Ends); get(k, "STL_PlaceV1", Place); get(k, "STL_AddonV1", Addon); get(k, "STL_GuardV1", Guard); get(k, "STL_GuardBoxV1", GuardBox); get(k, "STL_GuardedV1", Guarded); get(g, "STLG_RunV1", Run); get(g, "STLG_SoundV1", Sound); get(g, "STLG_LoopV1", Loop); get(g, "STLG_VersionV1", Version);
        get(g, "STLG_PlanV1", Plan); get(g, "STLG_PlanPieceV1", PlanPiece); get(g, "STLG_PlanStepV1", PlanStep); get(g, "STLG_PlanCheckV1", PlanCheck); get(g, "STLG_BoardV1", Board); get(g, "STLG_CountV1", Count); get(g, "STLG_MachineV1", Machine); get(g, "STLG_EventV1", Event); get(g, "STLG_StoreV1", Store); get(g, "STLG_HoldContractsV1", HoldContracts);
    }
};
