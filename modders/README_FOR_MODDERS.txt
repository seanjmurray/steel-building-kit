STEEL BUILDING KIT AND GRID: FOR CODE MODS
Interface version 1, from release 1.2. By Taco's Mods.

This file is for mods with a DLL. To add pieces and machines you need no code at all: see ADDON_GUIDE.txt.

Copy steel_kit_api.h into your project. It needs only windows.h and links to nothing: it finds our DLLs
while the game runs, and says "not there" when they are missing or older.

WHAT WE PROMISE
- A function with V1 in its name never changes. If one has to differ, a V2 appears beside it.
- Piece ids that were released (stl_...) are never renamed, removed or moved to another folder.
- STL_BoltedV1 stays as it is. Everything that works with 1.0 and 1.1 goes on working.

WHAT YOU CAN ASK
  Plan, PlanPiece, PlanStep   any building the site plan board can draw, as a list: piece, name, place, turn,
                              step, price, weight. For outlines on the site, part lists, prices and pad sizes.
                              Buildings of 8 or 4 m bays, 1 to 3 floors, square or with cut corners; 14 m
                              halls, also for a steelworks, workshop or press; road bridges
  PlanCheck                   how much of such a building stands at a place, piece by piece: missing, loose
                              or finished with every bolt in. No need to match pieces and slots yourself.
                              A wall may be a window, a door or a glass wall; the check knows
  Board                       the plan boards players set on the map, with what is planned and how far it is
  Ends                        bolted ends of one piece, such as 1 of 2
  Place                       every way our pieces go together (piece, host, place, turn), more than 1,000:
                              towers, turbines, power stations, loadouts, the mine shaft
  Machine                     all machines on power, which run, and what the others lack
  Store                       from 1.2.25: what every tank, container, coal box, bin and hopper holds, how much, and
                              how much fits: crude oil, fuel, coal, gravel ...
  Count                       totals and rates: tonnes loaded and weighed, steel, parts, oil, fuel, MW, income,
                              bolted pieces of any kind
  Event                       what just happened: a truck was loaded, a scale read a load, a part was made, a
                              plan was finished
  HoldContracts               hides our own contracts while yours run
  Guard, GuardBox, Guarded    from 1.2.46: takes finished buildings out of the building work and gives them back.
                              See example 0

  Run                         how hard a machine of your add-on works just now, 0 to 1 (ADDON_GUIDE.txt)
  Sound, Loop                 play one of our sounds, or a .wav of yours, at a place on the site
  Addon, Version              which add-ons are loaded, and which release this is

WHEN TO CALL
From the game's tick, on the host or in solo play. Guests do not have all the figures: send them yours, as you
do now. All of it is refreshed once a second.

EXAMPLES
0. A workshop with a switch: work or build. Call it once a second from the host's tick while the switch is on "work".
   Players who joined get it from the host's game by themselves.

    SteelKit kit;
    double at[3] = { x, y + 5, z }, half[3] = { 12, 8, 12 };                 // the middle of the building, and half its size
    if (kit.kit() && kit.GuardBox) {
        if (work) kit.GuardBox("my_workshop", "hall", at, yaw, half, SteelKit::FINISHED, 3000);
        else      kit.GuardBox("my_workshop", "hall", at, yaw, half, 0, 0);      // everything lights up and unbolts again at once
    }
   One piece alone: kit.Guard("my_workshop", piece_name, SteelKit::KEEP_BOLTS, 3000);
   Only the light: NO_OUTLINE. Only against slips of the finger: KEEP_BOLTS, the card then says "Part of a finished building".
   If your mod stops calling, all is as before after the milliseconds you gave, so nothing stays locked in a save.
   Loose pieces are not touched: what somebody is building in there can still be bolted in place.
   From a Luau script of an item, seconds in place of milliseconds:
    stl_grid.guard_box("my_workshop", "hall", x, y, z, yaw, 12, 8, 12, 7, 3)
    stl_grid.guard("my_workshop", piece_name, 2, 3)

1. A contract for any building, at any price. The player puts the first foundation down; the rest follows it.

    SteelKit kit;
    char set[64]; SteelKit::building(set, 3, 3, 2, true, true, true);      // 24 x 24 m, 2 floors, cut corners
    STLPlanV1 plan;
    if (kit.grid() && kit.Plan(set, &plan)) {
        double pay = plan.price * 2.5;                       // parts, crane work, profit
        double pad_w = plan.x1 - plan.x0 + 1.0, pad_l = plan.z1 - plan.z0 + 1.0;
    }
    // the first piece of the plan stands at `at` with turn `yaw` (SB_PlacedV1): where is the plan's origin?
    STLPlanPieceV1 first; kit.PlanPiece(set, 0, &first);
    double y0 = yaw - first.yaw, c = cos(y0), s = sin(y0);
    double origin[3] = { at[0] - (first.at[0] * c + first.at[2] * s), at[1] - first.at[1], at[2] - (-first.at[0] * s + first.at[2] * c) };
    unsigned char done[400];
    int finished = kit.PlanCheck(set, origin, y0, done, 400);
    if (finished == plan.pieces) { /* pay */ }

2. Your 14 x 18 m shop: SteelKit::hall(set, 3, 0, true, true). Ours has a gable at the rear only, so 50 pieces to
   your 51; keep your own count for the second gable, or leave it out.

3. A contract for work: "load 500 t of gravel".

    STLEventV1 e; kit.Event(~0u, &e); unsigned seen = e.number;       // when the contract begins
    while (kit.Event(seen, &e)) {                                      // once a second
        seen = e.number;
        if (!strcmp(e.kind, "truck_loaded") && !strcmp(e.what, "gravel")) tonnes += e.amount;
    }

4. "Deliver 20 t of steel": remember kit.Count("steel") at the start and compare. "Run 10 MW for an hour": look at
   kit.Count("mw_making").

5. While you offer contracts, once a second: kit.HoldContracts(5000);
   A player who uses both then sees only yours. Five seconds after you stop calling, ours return.

6. A sound where something happens, and one that goes on while your pump runs:

    double at[3] = { x, y, z };
    if (kit.Sound) kit.Sound("chime", at, 1.0, 0);                              // one of ours
    if (kit.Loop && running) kit.Loop("my_pump_1", "my_mod/pump", at, 1.0);     // every tick; mods\my_mod\sounds\pump.wav
   Each player's own game plays it, so call it in every game where it should be heard.

7. Fuel on the site: which tanks hold it, and how much. From 1.2.25, so check the pointer.

    STLStoreV1 t; double fuel = 0;
    if (kit.grid() && kit.Store) for (int k = 0; kit.Store(k, &t); k++)
        if (!strcmp(t.what, "fuel")) fuel += t.amount;                          // m3, 1000 l each. t.most: how much fits, t.at: where
   Tanks (stl_otank, 100 m3) and tank containers (stl_ocan, 20 m3) hold "crude_oil" or "fuel", never both. An empty
   one is listed with what = "". It tells you what is there; it takes nothing out.

IDS THAT CARRY A CONTRACT WELL
  Loading     stl_lo_l, stl_lo2_l (loadouts), stl_stkb (stacker), stl_scale, stl_scale2
  Making      stl_mill (steel), stl_fab (steel parts), stl_cast (concrete parts), stl_press (coal boxes)
  Power       stl_tp_base (coal station), stl_nacelle (turbine), stl_wheel (water wheel), stl_hyd_t (hydro)
  Mine        stl_sheave (shaft), stl_crusher, stl_sort, stl_sell (sales silo)

Every piece, with its size, weight and price: kit_pieces.csv.
Something missing? Tell us what you would like to ask, and it gets a function.
