Steel Building Kit ADDON for CZ Site 1.2.48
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
2. Close the game. Extract this zip (right-click, Extract All).
3. Drag the folder "mods" from the zip onto your Dirt Town folder and let Windows merge it. That is all.
   To find the Dirt Town folder: in Steam, right-click Dirt Town > Manage > Browse local files.
4. Start the game, press P on foot (CZ's menu key).
If the menu does not open, look in mods\modloader.log for "site_build.dll" and "FAILED to load (error
225)". That is your antivirus blocking CZ Site Build. Without it no piece of this kit can be placed.
See Protection history in Windows Security, and ask on CZ's page before you allow the file.

GOES WELL WITH
- Dirt Town Contractor by Unselfishcolt: run a construction company, with a contract that builds a shop
  from this kit                              https://www.nexusmods.com/dirttown/mods/768
- CZ Site Build and CZ Concrete Works by CZ: the ground this kit stands on. Thank you, CZ

TACO VALLEY, THE SHOWCASE MAP
A valley with 18 places where every part of the kit is set up and running. It is installed with the kit: start a new
game on the map Taco Valley 2, press F6, page Site, and choose "All of it", or a smaller version. See README_TACO_VALLEY.txt.
You do not want it? Delete mods\stl_demo and mods\taco_valley.

IS THIS THE REAL ONE
The zip you downloaded has a fingerprint (SHA-256). The right one is on the mod's own Nexus page, not in this
zip. See VERIFY.txt.

UPDATING FROM AN EARLIER VERSION
Close the game and do the same again: drag the folder "mods" of the new zip onto your Dirt Town folder and let Windows
replace the files. Saves and settings stay.
If you have a folder named tim_timber_code, delete it, or pieces bolt twice.
The deck pour forms from earlier test builds are no longer sold. If you used ADD BRIDGE FORMS.bat,
the file formwork.toml.before_stl next to CZ's formwork.toml is your original. Updating or
reinstalling CZ's formwork pack also removes the addition.

REMOVING THE MOD
1. In the game, demolish the pieces of the kit and of the add-on, and save.
2. Close the game and delete the stl_ folders and taco_valley in "mods".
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

PLACE WITHOUT A CRANE
F6, page Options, "Placing from the building view". The host's setting counts.
  By crane                as ever: set it down, crane it, bolt it
  In place, you bolt it   the piece goes to its place and is held there. Bolt it on foot before anything goes on it
  In place, bolted        it comes bolted, so you can put up a whole building without leaving the view
1. Press P and take the piece in hand
2. Point the mouse at the spot where it belongs: a column top, the gap between two columns, the top of four beams. The
   piece jumps there, turned the right way. Faint green boxes show where else it could go
3. Click. The next one comes to hand
CZ's snapping must be on. It stays on the ground? Then what should carry it is not all bolted yet, or the mouse is too
far from the place. Move the mouse a few metres away to set it down somewhere else.

LIFT BOLTED PARTS AS ONE (on trial, off until you switch it on)
F6, page Options, "Bolted parts move as one": On. The host's setting counts. Save your game first.
Parts that are bolted to each other, and to no foundation, then hang together: chain one of them and the crane takes
all of them. Set them down, or bring them over new footings and bolt one post: the whole goes to its place and its
other posts are bolted too. Take away what is under them and they fall. Until then nothing changes on a foundation.
1. Build a bay on ready-made bays and bolt it
2. Unbolt the feet of its columns
3. Chain the roof or a beam in the middle, and lift. Tag lines (H) turn it
The crane feels only the part on the chain, not the weight of the rest. It works when the host drives the crane.

MULTIPLAYER
- Everyone installs the same: Mod Loader, CZ's mods and the whole folder "mods" of this kit, all in the same versions.
  The game can hand a guest the pieces, but not the code: without it they see no bolts and can neither bolt nor cut.
- Something wrong? Both of you read on screen who has no link or another version. F6, page Crew shows it too.
- Guests bolt and unbolt like the host: stand at an end, press N. Everyone sees the same bolts and
  cards. Building, buying and moving pieces in the building menu stays with the host.
- The host decides who may bolt. Press F6 and open Crew: click what each player may do
  (nothing / bolt only / bolt, unbolt, cut). The last row is for everyone new. It is kept for each player, also for the next session.
- A guest who opens Crew there sees what they may do.
- "Build cards are hidden": press F6, Options.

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

BEAM SHEAR (sold at the station with the excavator's tools)
Set it down, drive the coupler of the game's excavator onto it. The thumb's keys work the jaws, the keys that turn a
tool turn the head. Close the jaws on bolted steel and keep the key held: a line on the screen counts until it is
through. A guard rail takes under a second, a truss up to five.
- A column, beam or girder is cut in two where you bite. The pieces are real: they fall, and you have to haul
  them. Let the jaws go before the next cut. While they are shut on a piece they hold it, so you can carry it
- Walls, floors and roofs come loose at the first bite. Bite again and they are cut into bent sheets; stairs and machines
  into tangles of steel. Everything can be cut down to pieces of about 1 m
- Each end has its own bolts. The foot of a cut column stays on its plate, its head stays on the beams above. Both halves
  of a cut beam stay on their posts, unless one is too long for its bolts: then it swings down and tears loose. Cut a beam
  near both ends to drop its middle; bite a short end once more to take it off
- What stood on the piece now hangs on the bolts that are left. If those carry it, it stays up. If not, they groan for
  a while and it breaks off as one part, and falls apart where it lands. Bolts that took over once are good for half the
  next time. F6, page Options, "How strong bolts are"
- Up to one and a half times what the bolts are good for, it groans and hangs on. The next cut near it brings it down
- The scrap bay (tab Site gear) buys cut steel for $160 a tonne: drop it in, or park the loaded truck in it for three seconds
- Foundations and concrete are not cut
- In multiplayer the host decides who may: it takes the same right as unbolting

SCRAP MAGNET (sold beside the beam shear)
Set it down, drive the coupler of the game's excavator onto it. The keys of the thumb switch it: arm up is live, arm down
is off. The keys that turn a tool turn it. Come within a metre of loose steel and it jumps up; the line on the screen says
how much hangs on it. Switch it off over the truck or the scrap bay.
- It takes everything of steel that is not bolted down: cut beams, sheets, tangles, whole loose parts. 5 tonnes in all,
  3.2 tonnes for one piece. Heavier pieces go to the shear or the crane
- The machine feels the weight. Too much too far out and the magnet cannot hold it
- Leave the seat and it lets go

WRECKING BALL (tab Site gear)
Hang it from a crane by the eye on top, with 8 to 12 m of chain, and start it swinging with the crane. Save first.
- What counts is how hard it hits. The line on the screen says how loose a part is; blows add up until it comes off
- Windows and doors come off first, then walls, floors, beams, and columns last. The 5 t ball hits twice as hard
- What hung on the part comes down by the same rules as after a cut. Dropped on a roof, it goes on into what carries the roof
- It breaks bolted steel of this kit only, not concrete and not other mods' buildings

IMPLOSION, the blasting box (tab Site gear)
Bring a building down with charges. Save first.
1. Set the box down, well away from the building. It can be carried: the pick-up key takes it and sets it down. Stand at it
   and press the key you bolt with: now you carry charges
2. Look at a bolted column or beam and press the same key: a charge sits where you look, and will cut it there. Press again for the next delay, 0 to 4
   seconds. The key that takes things down takes a charge off. A yellow dot shows each charge and its delay
3. Back at the box press that second key twice: a horn, five seconds, and they go off. Press it again in those five seconds
   and nothing happens
- Columns of the ground floor count most. One or two are not enough: the building holds, by the rules of every cut
- The order decides where it falls. The middle first and the outside half a second later: it folds in on itself. One side
  first: it lies over to that side. All at once: straight down, and it spreads more
- When all lies still you get one to five stars: how much came down, and how much of it lies where the building stood
- 80 charges at most. They are gone when you leave the game. In multiplayer it takes the same right as cutting
- It knocks bolted steel of this kit loose. Concrete, the ground and other mods' buildings stay as they are

STAGING PAD (tab Planning and foundations)
Have the parts of a site plan brought and laid out beside the job, in the order you build them.
1. Set a site plan board and choose what to build. Lay its foundations: those are made at their place, not on the pad
2. Set the pad within 150 m of it, where the crane reaches. It is 18 x 10 m and wants level ground
3. Stand on it: the key on the card brings the next parts, as many as there is room for, at their price
4. Green light shows the part to take next and where it goes. Once it is off the pad, its place stays lit until it is bolted
Floors, walls and roofs lie in stacks, beams and columns in rows, bridge girders may stand out at both ends. Bring more
whenever there is room. Parts too large for the pad come from the build menu.

BUILD A SECTION ON THE GROUND, LIFT IT IN ONE PIECE
1. Stand a column upright anywhere on level ground, look at it and press N: it is braced there
2. Stand the next one 8 m or 4 m beside it and press N: it goes exactly in line. Two make a frame, four make a bay
3. Bolt beams, floor, walls and roof to them as always
4. Look at any part of it and press J: it is free for the crane, as one. The card says how many parts, and the toast how
   heavy it is. Hook the chain where the green light is, or one chain to each green light: then it hangs level. The crane
   feels all of its weight
5. Hang it over anchor plates, a ready-made bay or the columns of the floor below, look at one foot and press N. If the
   chains still hold it too high, it says how far: lower the hook, and it goes on by itself. It keeps the way it hangs, to
   the nearest quarter turn, and the other feet are bolted too. Or set it down on the ground and press J again
You can also lift a bay you built on a foundation: take out the bolts at the feet of its columns, then press J.
The same goes for the rest of the kit:
- What stands by itself and carries something is braced with N where it stands: the bottom of a turbine or power line
  tower, a pole, a crusher or tank frame, headframe legs, a boiler, a floor with its railings. Bolt the rest on, J, lift
- A bridge span: set two assembly stands (tab Bridges, for the wide or the narrow bridge) 6, 12 or 24 m apart on level
  ground. Girders, slabs and rails go on them as on piers. J frees the one span between two stands. Hang it over the
  piers, N at a girder
- A steel hall: assembly stands for the hall (tab Steel buildings), 6 m apart. Columns, truss, eaves, roof and walls as on
  the bases. J frees all of it. Hang it over bases or anchor plates, N at a column

The sounds of cutting, blasting and falling steel are made from recordings given away freely (CC0) by Kenney (kenney.nl) and by rubberduck, AntumDeluge, n4, EZduzziteh, Spring Spring and others on OpenGameArt.org.

DOORS
Walls with a door and the wall with the truck doorway have doors that open when somebody comes near, on foot or in a
machine. Hold O (d-pad left) for a second beside one to switch it to manual; a short press then opens or shuts it.
They need the folder cz_site_build_pack_code of CZ Site Build Pack. Without it the doorways are open.

QUESTIONS, BUGS, IDEAS
Discord: https://discord.gg/mrkXR2KN9g
