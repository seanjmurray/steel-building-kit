STEEL BUILDING KIT 1.2.21
by Taco's Mods

Crane-built steel buildings, bridges, power, wind and water towers, mine plant and site equipment
for CZ Site Build. Place the footings from the menu, crane each piece into place, bolt it on.
Back up any save you care about before you use it. The add-on Grid and Contracts, in the same
zip, brings power, oil, coal, conveyors and contracts: see README_GRID.txt.

REQUIRED
- Dirt Town, game build 8bc760ee0dcf (shown on the main menu). The normal version, not a beta.
- Dirt Town Mod Loader (tested with 4.1.6)   https://www.nexusmods.com/dirttown/mods/87
- CZ Site Build (1.1.22 or newer)         https://www.nexusmods.com/dirttown/mods/550
OPTIONAL
- CZ Concrete Works (tested with 1.2.5), to pour your own bridge piers. Follow its own instructions.
CZ's mods and the Mod Loader are not included in this download.

INSTALL
1. Install the Mod Loader and CZ Site Build first, and check that CZ's Construction menu works.
2. Close the game. In Steam: right-click Dirt Town > Manage > Browse local files.
3. Copy the five folders stl_steel, stl_steel_code, stl_grid, stl_grid_code and stl_survey into
   the "mods" folder. For the kit without the add-on, copy only the first two.
4. Check that you have:   mods\stl_steel\mod.toml   and   mods\stl_steel_code\mod.toml
5. Start the game, press P on foot (CZ's menu key).
If the menu does not open, look in mods\modloader.log for "site_build.dll" and "FAILED to load (error
225)". That is your antivirus blocking CZ Site Build. Without it no piece of this kit can be placed.
See Protection history in Windows Security, and ask on CZ's page before you allow the file.

GOES WELL WITH
- Dirt Town Contractor by Unselfishcolt: run a construction company, with a contract that builds a shop
  from this kit                              https://www.nexusmods.com/dirttown/mods/768
- CZ Site Build and CZ Concrete Works by CZ: the ground this kit stands on. Thank you, CZ

SHOWCASE MAP (OPTIONAL)
A flat site and a sign that sets up every piece by itself, in about five minutes. Not needed to play. See
README.txt in the folder "Optional showcase map".

IS THIS THE REAL ONE
The zip you downloaded has a fingerprint (SHA-256). The right one is on the mod's own Nexus page, not in this
zip. See VERIFY.txt.

UPDATING FROM AN EARLIER VERSION
Close the game, delete the old stl_ folders in "mods", then copy the new ones.
If you have a folder named tim_timber_code, delete it, or pieces bolt twice.
The deck pour forms from earlier test builds are no longer sold. If you used ADD BRIDGE FORMS.bat,
the file formwork.toml.before_stl next to CZ's formwork.toml is your original. Updating or
reinstalling CZ's formwork pack also removes the addition.

REMOVING THE MOD
1. In the game, demolish the pieces of the kit and of the add-on, and save.
2. Close the game and delete the five stl_ folders in "mods".
The game may keep its own installed copy under %APPDATA%\Dirt Town\<number>\mods.
Delete the stl_ folders there too if pieces still appear.

KEYS (on foot. Rebind them in the Mod Loader's settings)
  N    bolt the end you are standing at. Press again to unbolt it
  B    choose what N works on: everything, beams, decks, rails and arches,
       walls and roof, other pieces
  J    pin a mat, crib, ramp or scaffold piece. Press again to release it
  F6   the menu of Grid and Contracts: guide, site, crew, options, and all keys to change.
       Options hides or shows the build cards; hidden, they lock all bolts. They always come
       back when the game is started again
CZ's own mods use some of the same letters in places. Rebind if two things happen at once.

HOW TO BUILD
1. Place the footings from the menu.
2. Crane a piece close to its place. A card tells you about the piece you are near.
3. When the card says "Lined up", walk to an end and press N.
4. Long pieces have two ends. Bolt both. Bolt heads appear on each finished end.
5. A piece can carry the next one only when both its ends are bolted. Build from the bottom up.
If two pieces are stacked and N picks the wrong one, press B and choose a kind.

WHAT GOES ON WHAT
Building (one 6 m bay, 14 m wide)
  2 column base pairs, edge to edge - 4 columns - 2 roof trusses - 2 eave beams - 2 roof panels -
  side and back wall sheets (three rows, bottom up) - gable ends
Steel frame building, any size (Steel buildings tab)
  See STEEL FRAME BUILDINGS below
Bridge
  Pour your own piers with level tops. Set cast-in bearing plates on each pier,
  6, 12 or 24 m apart. The second set snaps into line with the first.
  4-girder plates need a pier top about 10 m wide, 2-girder plates about 4.5 m.
  Then girders, deck slabs, guard rails. Four girders (or two) per span.
  12 m span: four deck slabs. 24 m span: truss girders, eight slabs, side arches or rails.
Power tower    footings, bottom, middle, top, cross-arm
Wind turbine   footing, three tower sections, nacelle, rotor
Water tower    footings, legs, tank
Substation     equipment pad, then one machine on each pad
Plant tower    footings, frame, then crusher, screen or surge bin. The inclined conveyor bolts
               to an open end of the frame
Raised belt    footings, trestles, spans
Mine shaft     footings, headframe legs, hoist deck. The winder bolts to its own base
Site access    crane mats, ramps, cribbing and scaffold. Crane into place, pin with J
Hauling        set the haul skid on a lowboy, crane parts between its posts, chain over the load

MORE BRIDGES (Bridges tab)
- Through truss, for a 24 m span on truss girders: a truss side along each edge of the deck in place
  of the guard rails, then three overhead braces across the top of a wide bridge. 6.2 m of room.
- Cable mast: crane it onto a bolted deck slab over a pier, inside the rail, one on each side. Its
  cables find the deck slabs within 18 m by themselves (seen with Grid and Contracts). Looks only.
- Bridge lamp (Bridges tab, part of Grid and Contracts): crane it onto the deck beside the
  middle of a bolted guard rail, on the road's side, and bolt it. A side arch or truss side has two
  places. It has its own solar panel and needs no wires. It glows, but does not light up the road.
- Footbridge: set two towers 13.2 m apart at the same height, crane the footbridge onto them and
  bolt both ends. 5.7 m of room under it.

STEEL FRAME BUILDINGS (Steel buildings tab)

Everything is on a grid of 8 x 8 m bays, each storey 5 m high. The menu lists the pieces in the
order you need them.
1. Pour a level slab with CZ Concrete Works and let it set. Set an anchor plate where each column
   goes. The next one clicks 8 m from any plate, at the same height: long halls, L shapes, wings.
   Leave half a metre of concrete outside the outer plates. The top of your pour is the floor.
   No concrete mod? Set the plates on level ground, or use the ready-made bays: they click side by
   side and have a footing at each corner.
2. Columns on the plates.
3. Floor beams between two column tops, on all four sides of a bay. They lie on the seats of the
   columns. Bays side by side share the beam between them.
4. A floor onto the four beams, or 5. a roof if it is the top. Bolt it at each of its four edges.
5. On a floor, begin again with columns for the next storey.
6. Walls between two columns: plain, windows, glass, door, truck doorway. Leave them out where
   two bays should be one room.
Stairs stand under a floor with a stair opening. Guard rails go on open edges.
You can go on building years later: set another anchor plate 8 m from the old hall.

MULTIPLAYER
- Everyone needs the same folders, in the same version, and the Mod Loader.
- Guests bolt and unbolt like the host: stand at an end, press N. Everyone sees the same bolts and
  cards. Building, buying and moving pieces in the building menu stays with the host.
- The host decides who may bolt. Press F6 and open Crew: click what each player may do
  (nothing / bolt / bolt and unbolt). The last row is for everyone new. It is kept for each player, also for the next session.
- A guest who opens Crew there sees what they may do.
- "Build cards are hidden": press F6, Options.
- No link to the host? The Bolting wrench (Site gear tab) still works then: put it down at an end.

KNOWN LIMITS
- Without Grid and Contracts, plant, power, turbine and tank pieces are structure only. With it
  they make power, pump, crush and turn.
- Cranes and trailers must be big enough for the piece. Large pieces are a tight haul.
- Not all pieces have been built and tested in the game. Please report what you find.

REPORTING A PROBLEM
Send: what you did, what you expected, what happened, a screenshot,
mods\modloader.log, and whether you were host or guest.

CREDITS
Built on CZ Site Build by CZ. Runs on the Dirt Town Mod Loader.
Code, 3D models, menu pictures and text were made with AI (Claude), directed and tested by Taco's Mods.
