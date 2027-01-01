// The site guide: chapters of steps. A step with a count ticks itself off when the site has it (the same counts as the contracts'); one without is ticked by hand.
// The drawing beside it is built from the pieces' own places, so it cannot differ from what bolts together.
#pragma once
#include <string>
#include <vector>
#include "shapes.h"
struct GuideStep { const char* text; const char* count; double need; };
struct GuidePiece { int step; const char* id; int host, nth; double x, y, z, yaw; };      // host: the piece of this list it is bolted to (-1: on the ground at x, y, z); nth: which of that piece's places
struct GuideChapter { const char* name; const char* intro; std::vector<GuideStep> steps; std::vector<GuidePiece> scene; };
static const double Q_ = 1.5707963267948966;
inline const std::vector<GuideChapter>& Guide() {
    static const std::vector<GuideChapter> G = {
    { "Start here", "Everything is craned into place and bolted by hand. Learn this once and every other chapter is the same work.", {
        { "Press P on foot: CZ's building menu opens. Our tabs begin at Planning and foundations. Set a foundation on level ground.", "", 0 },
        { "Get a crane from the station and lift a piece close to its place on the foundation.", "", 0 },
        { "Look at the piece. Green: press {N} and it is bolted. Amber: set it closer. Blue: it is bolted, {N} takes the bolts out.", "#bolted", 1 },
        { "Long pieces have two ends, floors have four edges. The white box shows which one you look at. Bolt them all: only then it carries the next piece.", "#bolted", 5 },
        { "At boards, bins and plants press {T} to set them. {>} and {<} turn the pages of power, income and orders.", "", 0 } },
      { { 0, "stl_m_slab", -1, 0, 4, 0, 4, 0 }, { 1, "stl_m_col", -1, 0, 0, .3, 0, 0 }, { 2, "stl_m_col", -1, 0, 8, .3, 0, 0 }, { 2, "stl_m_col", -1, 0, 0, .3, 8, 0 }, { 2, "stl_m_col", -1, 0, 8, .3, 8, 0 }, { 3, "stl_m_beam", -1, 0, 4, 4.805, 0, Q_ }, { 3, "stl_m_beam", -1, 0, 0, 4.805, 4, 0 } } },
    { "Plan it", "The site plan board shows the building before you buy it: what it takes, what it costs, where each piece goes.", {
        { "Set a site plan board where the job begins. The building goes up behind it.", "stl_plan", 1 },
        { "Press {T} at the board. Take a ready design, a whole plant, or choose the sizes. The list under the drawing is your shopping list.", "", 0 },
        { "White paint shows the edge of the floor and a cross for each column. Cones stand outside the corners.", "", 0 },
        { "Lay the first foundation in the paint. The plan moves to it, so it need not be exact.", "#plans", 1 },
        { "In the building view, press P, the next pieces show in amber. Each is ticked off when it is bolted.", "", 0 } },
      { { 0, "stl_plan", -1, 0, 4, 0, -4, 0 }, { 3, "stl_m_plate", -1, 0, 0, 0, 0, 0 }, { 3, "stl_m_plate", -1, 0, 8, 0, 0, 0 }, { 3, "stl_m_plate", -1, 0, 0, 0, 8, 0 }, { 3, "stl_m_plate", -1, 0, 8, 0, 8, 0 }, { 4, "stl_m_col", -1, 0, 0, .03, 0, 0 }, { 4, "stl_m_col", -1, 0, 8, .03, 0, 0 }, { 4, "stl_m_col", -1, 0, 0, .03, 8, 0 }, { 4, "stl_m_col", -1, 0, 8, .03, 8, 0 } } },
    { "Steel building", "Bays of 8 x 8 m, each floor 5 m high, as many as you like in any direction.", {
        { "Set a ready-made bay. Or pour a level floor with CZ's concrete and set an anchor plate where each column goes.", "#floors", 1 },
        { "Bolt a column at each of the four corners.", "stl_m_col", 4 },
        { "Lay a floor beam between two column tops, on all four sides. Bolt both ends.", "stl_m_beam", 4 },
        { "Lower a roof onto the beams, or a floor if you go on up. Bolt its four edges.", "#tops", 1 },
        { "Fill the sides: walls, windows, glass, a door, a truck doorway.", "#walls", 3 } },
      { { 0, "stl_m_slab", -1, 0, 4, 0, 4, 0 }, { 1, "stl_m_col", -1, 0, 0, .3, 0, 0 }, { 1, "stl_m_col", -1, 0, 8, .3, 0, 0 }, { 1, "stl_m_col", -1, 0, 0, .3, 8, 0 }, { 1, "stl_m_col", -1, 0, 8, .3, 8, 0 }, { 2, "stl_m_beam", -1, 0, 4, 4.805, 0, Q_ }, { 2, "stl_m_beam", -1, 0, 4, 4.805, 8, Q_ }, { 2, "stl_m_beam", -1, 0, 0, 4.805, 4, 0 }, { 2, "stl_m_beam", -1, 0, 8, 4.805, 4, 0 }, { 3, "stl_m_roof", -1, 0, 4, 5.305, 4, 0 }, { 4, "stl_m_gate", -1, 0, 4, .56, 0, 0 }, { 4, "stl_m_wall", -1, 0, 0, .56, 4, Q_ }, { 4, "stl_m_win", -1, 0, 8, .56, 4, Q_ } } },
    { "Bridge", "Spans of 6, 12 or 24 m, 6 or 12 m wide. The piers are yours to pour.", {
        { "Pour a pier on each bank and in the water with CZ's forms, the tops level.", "", 0 },
        { "Set cast-in bearing plates on the piers, 12 m apart. The second one snaps into line with the first.", "#bearings", 2 },
        { "Crane a girder onto each pair of plates and bolt both ends.", "#girders", 2 },
        { "Lay deck slabs side by side on the girders and bolt them.", "#slabs", 4 },
        { "Bolt guard rails along both sides.", "#rails", 2 } },
      { { 1, "stl_embed2", -1, 0, 0, 0, 0, 0 }, { 1, "stl_embed2", -1, 0, 0, 0, 12, 0 }, { 2, "stl_girder", -1, 0, 1.8, .1, 6, 0 }, { 2, "stl_girder", -1, 0, -1.8, .1, 6, 0 }, { 3, "stl_slab2", -1, 0, 0, .9, 1.5, 0 }, { 3, "stl_slab2", -1, 0, 0, .9, 4.5, 0 }, { 3, "stl_slab2", -1, 0, 0, .9, 7.5, 0 }, { 3, "stl_slab2", -1, 0, 0, .9, 10.5, 0 }, { 4, "stl_rail", -1, 0, 2.8, 1.15, 6, 0 }, { 4, "stl_rail", -1, 0, -2.8, 1.15, 6, 0 } } },
    { "First power", "Wooden poles carry what your plant needs. Cables hang themselves between poles and to machines.", {
        { "Set a grid office. It sells what you do not use, and buys what you lack.", "stl_office", 1 },
        { "Set wooden pole footings, 60 m apart at most, the first within 40 m of the office. Bolt a pole on each.", "stl_gpole", 2 },
        { "Bolt a generator to its base within 40 m of a pole. It makes 2 MW when it is needed.", "~n", 1 },
        { "Crane a street light onto its base within 40 m of a pole. It lights when power reaches it.", "#lights", 1 },
        { "Hang a pole transformer on a pole: that one then reaches machines 70 m off. Good every few poles.", "stl_ptrafo", 1 },
        { "Stand at the office and turn its pages with {>}. The page What needs attention tells what is not wired.", "", 0 } },
      { { 0, "stl_office", -1, 0, -9, 0, 3, 0 }, { 1, "stl_gpole_f", -1, 0, 0, 0, 0, 0 }, { 1, "stl_gpole", 1, 0, 0, 0, 0, 0 }, { 1, "stl_gpole_f", -1, 0, 0, 0, 20, 0 }, { 1, "stl_gpole", 3, 0, 0, 0, 0, 0 }, { 2, "stl_b_genset", -1, 0, 8, 0, 3, 0 }, { 2, "stl_genset", 5, 0, 0, 0, 0, 0 }, { 3, "stl_lamp_f", -1, 0, 7, 0, 18, 0 }, { 3, "stl_lamp", 7, 0, 0, 0, 0, 0 }, { 4, "stl_ptrafo", 4, 0, 0, 0, 0, 0 } } },
    { "Wind turbine", "3 MW from the wind, on the medium line: steel poles, up to 100 m apart.", {
        { "Set the footing. The small place beside the tower is for the transformer: turn it to where the line comes from.", "stl_wfoot", 1 },
        { "Stack the three tower sections. Bolt each before the next.", "stl_wsec3", 1 },
        { "Lift the nacelle onto the tower, then the rotor to its nose.", "stl_rotor", 1 },
        { "Crane the turbine transformer onto its small place and bolt it. The line comes down to it, clear of the tower.", "stl_wtrafo", 1 },
        { "Bolt a medium line pole within 40 m, and bring that line to an office, or to wooden poles through a medium transformer.", "~w", 1 } },
      { { 0, "stl_wfoot", -1, 0, 0, 0, 0, 0 }, { 1, "stl_wsec1", 0, 0, 0, 0, 0, 0 }, { 1, "stl_wsec2", 1, 0, 0, 0, 0, 0 }, { 1, "stl_wsec3", 2, 0, 0, 0, 0, 0 }, { 2, "stl_nacelle", 3, 0, 0, 0, 0, 0 }, { 2, "stl_rotor", 4, 0, 0, 0, 0, 0 }, { 3, "stl_wtrafo", 0, 0, 0, 0, 0, 0 }, { 4, "stl_mpole_f", -1, 0, 14, 0, 0, Q_ }, { 4, "stl_mpole", 7, 0, 0, 0, 0, 0 } } },
    { "Quarry", "Tip rock at one end, get it sorted, crushed and heaped at the other.", {
        { "Set a conveyor feed on level ground. Its yellow chutes are where belts begin.", "#feeds", 1 },
        { "Crane conveyor sections end to end from a chute. Ends within 5 m of each other link by themselves.", "#sections", 1 },
        { "Bolt a stacker to its base at the end of the belt.", "#stackers", 1 },
        { "Bolt a wooden line pole within 40 m, on a line that reaches the office. One pole serves the whole line of belts.", "#belts", 1 },
        { "Tip anything between the walls of the feed. It comes out under the stacker.", "", 0 },
        { "For gravel: a plant tower within 20 m of the feed, a jaw crusher bolted on top, and power for it.", "@stl_crusher", 1 } },
      { { 0, "stl_feed", -1, 0, 0, 0, 0, 0 }, { 1, "stl_cv12", -1, 0, 0, 0, -13, 0 }, { 2, "stl_stk_f", -1, 0, 0, 0, -23, 3.14159265 }, { 2, "stl_stk", 2, 0, 0, 0, 0, 0 }, { 3, "stl_gpole_f", -1, 0, -8, 0, -15, 0 }, { 3, "stl_gpole", 4, 0, 0, 0, 0, 0 }, { 5, "stl_pfoot", -1, 0, 13, 0, -4, 0 }, { 5, "stl_pframe", 6, 0, 0, 0, 0, 0 }, { 5, "stl_crusher", 7, 0, 0, 0, 0, 0 } } },
    { "Mine shaft", "It hoists 3 m3 a minute, two thirds rock and one third ore, and never runs dry.", {
        { "Set the shaft footings. Conveyors take the ore away at the yellow chute.", "stl_hfoot", 1 },
        { "Bolt the headframe legs on, then the hoist deck.", "stl_sheave", 1 },
        { "Bolt the winder to its base within 40 m, and give it power from a wooden line pole.", "@stl_winder", 1 },
        { "Lead conveyors from the chute to a sorting station set on Ore, and on to a sales silo.", "@stl_sell", 1 },
        { "Ore in the silo is sold as it comes. The rock goes out at the side of the sorting station.", "#mined", 1 } },
      { { 0, "stl_hfoot", -1, 0, 0, 0, 0, 0 }, { 1, "stl_hframe", 0, 0, 0, 0, 0, 0 }, { 1, "stl_sheave", 1, 0, 0, 0, 0, 0 }, { 2, "stl_b_winder", -1, 0, 0, 0, 15, 3.14159265 }, { 2, "stl_winder", 3, 0, 0, 0, 0, 0 }, { 3, "stl_cv12", -1, 0, 0, 0, -11, 0 }, { 3, "stl_sell_f", -1, 0, 0, 0, -21, 0 }, { 3, "stl_sell", 6, 0, 0, 0, 0, 0 } } },
    { "Coal station", "25 MW, the biggest plant there is. Each piece has its marked place on the foundation.", {
        { "Set the foundation on level ground.", "stl_tp_base", 1 },
        { "Furnace block, upper boiler and steam drum go on top of each other.", "stl_tp_drum", 1 },
        { "The ash filter behind the boiler, then the stack in three lengths.", "stl_tp_st3", 1 },
        { "Turbine, generator and the steam main, then the cooling tower and the coal feeder.", "stl_tp_gen", 1 },
        { "Bolt up a tower with its cross-arm within 40 m of the generator, and an office on that line.", "stl_tarm", 1 },
        { "Give it fuel: duff in a bunker, coal boxes in the bay, or oil at a burner. It lights by itself.", "#steam", 1 } },
      { { 0, "stl_tp_base", -1, 0, 0, 0, 0, 0 }, { 1, "stl_tp_boil1", 0, 0, 0, 0, 0, 0 }, { 1, "stl_tp_boil2", 1, 0, 0, 0, 0, 0 }, { 1, "stl_tp_drum", 2, 0, 0, 0, 0, 0 }, { 2, "stl_tp_duct", 0, 0, 0, 0, 0, 0 }, { 2, "stl_tp_st1", 0, 0, 0, 0, 0, 0 }, { 2, "stl_tp_st2", 5, 0, 0, 0, 0, 0 }, { 2, "stl_tp_st3", 6, 0, 0, 0, 0, 0 }, { 3, "stl_tp_turb", 0, 0, 0, 0, 0, 0 }, { 3, "stl_tp_gen", 0, 0, 0, 0, 0, 0 }, { 3, "stl_tp_pipe", 0, 0, 0, 0, 0, 0 }, { 3, "stl_tp_cool", 0, 0, 0, 0, 0, 0 }, { 3, "stl_tp_feed", 0, 0, 0, 0, 0, 0 } } },
    { "Oil", "Find it, drill it, pump it, pipe it. Sell it raw or make fuel of it.", {
        { "Tow the survey trailer and stand still for 5 seconds. It tells how much oil is there and where it gets better.", "#surveyed", 1 },
        { "Set a well pad on the best spot. Bolt the derrick to it: 3 minutes of drilling.", "stl_well_f", 1 },
        { "Swap the derrick for a pumpjack, with power from a wooden line pole.", "#wells", 1 },
        { "Crane pipe sections end to end. Look at each joint and press {N}: only bolted joints carry oil.", "#pipes", 2 },
        { "Pipe it to a tank, a fuel depot that pays, an oil burner, or a refinery.", "stl_otank", 1 },
        { "The refinery makes fuel at twice the price: crude in at the brown end, fuel out at the green end.", "stl_ocol", 1 } },
      { { 1, "stl_well_f", -1, 0, 0, 0, 0, 0 }, { 2, "stl_pjack", 0, 0, 0, 0, 0, 0 }, { 3, "stl_pipe", -1, 0, 0, 0, -13.5, 0 }, { 4, "stl_otank_f", -1, 0, 0, 0, -26, 0 }, { 4, "stl_otank", 3, 0, 0, 0, 0, 0 }, { 5, "stl_oref_f", -1, 0, 14, 0, -26, 0 }, { 5, "stl_oheat", 5, 0, 0, 0, 0, 0 }, { 5, "stl_ocol", 5, 0, 0, 0, 0, 0 } } },
    { "Your own parts", "Dig iron ore and gravel, and your plants make building parts of it. You then pay nothing for them.", {
        { "Bolt a steelworks to its base, with power, and lead a conveyor with iron ore to its yellow mark.", "@stl_mill", 1 },
        { "Every m3 of ore gives 1.5 t of steel. A bolted roof over it gives 15% more.", "#steelmade", 1 },
        { "Bolt a workshop within 60 m. Press {T} at it to choose what it makes: columns, beams, girders and more.", "@stl_fab", 1 },
        { "A precast plant makes floors and deck slabs of gravel and sand from a conveyor.", "@stl_cast", 1 },
        { "Finished parts wait in stock. Buy the same piece in the menu and its price comes back.", "#made", 1 } },
      { { 0, "stl_mill_f", -1, 0, 0, 0, 0, 0 }, { 0, "stl_mill", 0, 0, 0, 0, 0, 0 }, { 2, "stl_fab_f", -1, 0, 20, 0, 0, 0 }, { 2, "stl_fab", 2, 0, 0, 0, 0, 0 }, { 3, "stl_cast_f", -1, 0, 40, 0, 0, 0 }, { 3, "stl_cast", 4, 0, 0, 0, 0, 0 } } },
    { "Loading trucks", "Conveyors fill a bin, the bin fills the game's own trucks to the tonne.", {
        { "Set the loadout footings, bolt on the legs, then the bin. Trucks drive through between the yellow marks.", "stl_lo", 1 },
        { "Lead a conveyor to the yellow mouth at its side, and give it power from a wooden line pole.", "@stl_lo_l", 1 },
        { "Set down a truck gate for the material anywhere within 12 m. It goes to its place by itself.", "#gates", 1 },
        { "Press {T} beside the bin and choose the tonnes for each truck. Then stop a truck under the spout.", "", 0 },
        { "Set a truck scale, and bolt its board on a base within 15 m of it.", "@stl_scr", 1 },
        { "Drive on, stop in the middle, wait for the green light.", "#scaled", 1 },
        { "Trucks of 100 to 400 t: the large loadout, the large truck gates and the 26 m scale work the same way.", "", 0 } },
      { { 0, "stl_lo_f", -1, 0, 0, 0, 0, 0 }, { 0, "stl_lo_l", 0, 0, 0, 0, 0, 0 }, { 0, "stl_lo", 1, 0, 0, 0, 0, 0 }, { 1, "stl_cv12", -1, 0, -13, 0, 0, Q_ }, { 2, "stl_ch_gravel", -1, 0, 5.8, 0, -1.7, 0 }, { 4, "stl_scale", -1, 0, 0, 0, 22, 0 }, { 4, "stl_scr_f", -1, 0, 7.5, 0, 22, Q_ }, { 4, "stl_scr", 6, 0, 0, 0, 0, 0 } } },
    { "With friends", "Everyone sees the same bolts, belts and levels, and may lend a hand.", {
        { "Every player installs the mods: same folders, same version, CZ's too. Without them one sees the pieces, but no bolts.", "", 0 },
        { "Guests bolt with {N} like the host. Building and buying in the menu stays with the host.", "", 0 },
        { "Host: the Crew page of this menu ({M}) lists the players. Cutting beams needs \"Bolt, unbolt, cut\".", "", 0 },
        { "Build cards gone, bolts locked? The Options page of this menu brings them back.", "", 0 } }, {} } };
    return G;
}
