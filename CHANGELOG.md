# Changelog

## 1.2.48, with Grid and Contracts 1.2.48

**New**

- Hydro: you say which river intake feeds which turbine. Stand at one, press the key on its card and give it a number, 1 to 9; give the other the same number. The card shows the number and how far off the other one is. Without numbers they find each other as before
- Beam shear: its head leans 50 degrees forward on the coupler, so with the bucket cylinder run out the jaws reach ahead instead of hanging down
- Mended: on a new install of 1.2.35 to 1.2.47 the truck bins, stackers and loadouts filled no truck. A file was missing
- Mended: a big flag stood still until its pole was bolted down. It waves either way
- Mended: the kit's tabs in the building menu stand in their order again, and the flags are in the tab Content creators
- Implosion: the blasting box (tab Site gear). Set charges on columns and beams, each with its delay, push the plunger, and get one to five stars for how much came down and how neatly. Each charge blows the steel in two right where you put it. The box is carried by hand: the key that picks things up
- New sounds for taking a building down, from recordings of real steel, rock and blasts: the charges, heavy parts that land, beams that bounce and ring, sheet metal, the jaws of the shear, steel under load. When a whole part of a building goes, there is one long sound under it all
- A cut piece or a heap of scrap no longer comes with the sound of a machine being delivered
- German and French: F6, page Options, "Language". Menu, guide, cards and messages. By itself it takes the language of Windows. Names of pieces stay as they are in the building menu. The texts are in mods\stl_grid_code\lang: corrections are welcome
- A beam that is cut in its span: only a metre stays at each end where the bolts are, the middle comes down. Cut ends no longer hang on a floor or a wall they only touch
- Gone: the Bolting wrench. Everybody who is let bolts with the bolt key. Wrenches in old saves stay and can be sold
- For modders: a mod can take a finished building out of the building work and give it back, for a workshop with a switch. See Guard and GuardBox in steel_kit_api.h
- A tab for content creators: The Wild Bys on a flagpole of 8 m, the big one of 14 m, and a logo sign 3 m wide. Taco's Mods has both flags there too, a logo sign, a feather flag, a banner of 6 m, a pop-up tent, and a giant taco for the roadside
- Dust where parts of a building land
- F6 says it better when a transformer is full: what to add, not only that it is full

**Good to know**

- Saves and settings carry over. No piece was removed or renamed
- The versions between 1.2.44 and 1.2.48 were test builds
- In multiplayer every player needs 1.2.48

## 1.2.44, with Grid and Contracts 1.2.44

**New**

- Staging pad (tab Planning and foundations): the next parts of a site plan are brought to it and laid out in the order you build them. Green light shows the part to take next, and where it goes
- Wrecking ball, 2.5 t and 5 t (tab Site gear): hang it from a crane by its eye and swing it into bolted steel. Each part stands a certain blow: windows least, walls more, columns most. Small blows add up. What hung on the part comes down by the same rules as after a cut
- The pipe of a hydro turbine: up over the bank, along the ground on piers, down a cliff close to its face, with bends and collars, straight into the turbine. With several turbines side by side no pipe crosses another
- Taco Valley can only be built on its own map. On any other map the button is gone, and nothing of it comes
- The flag of Newfoundland and Labrador, on the 8 m flagpole and on the big one of 14 m (tab Scenery)
- Multiplayer says what is wrong: when a player has no link to the kit, or another version of it, both of you read it on screen. F6, page Crew shows it too. Without that link a player sees no bolts and can neither bolt nor cut
- The Crew buttons say what they do: "Bolt only" and "Bolt, unbolt, cut". Cutting needs the second
- Guests see the pipes of the hydro turbines follow the ground, like the host does
- Mended: the scrap magnet did nothing for a guest. The host's game pulls for them now
- Mended: a guest without a link read "Cut through" though nothing was cut
- F6, page Options is one page for a guest: the sounds first, then everything else each player sets for themselves
- The kit says so on screen when CZ Site Build is missing or did not start. It can do nothing without it
- modloader.log keeps a line for every freeze longer than a quarter of a second: how long, how busy the computer was, the rain

**Good to know**

- The versions between 1.2.37 and 1.2.44 were test builds. Saves and settings carry over. No piece was removed or renamed
- In multiplayer every player needs 1.2.44

## 1.2.37, with Grid and Contracts 1.2.37

**New: demolition**

- Beam shear: an excavator tool that cuts bolted steel. Beams and columns are cut in two where you bite, floors, walls and roofs into sheets, stairs and machines into tangles, all real pieces with a lifting eye. A folder of its own: stl_shear
- Every end of a beam or column has its own bolts, and bolts have a strength. What stood on a cut post hangs on the bolts that are left: they groan, hold or let go, and what breaks off falls as one part. "How strong bolts are" on the page Options (F6) changes it
- Scrap magnet: an excavator tool that picks up loose and cut steel, up to 5 tonnes
- Scrap bay (tab Site gear): buys cut steel, $160 a tonne
- Its own sounds for cutting, tearing and falling steel

**New: build on the ground, lift it in one piece**

- N braces the first part where it stands, bolt the rest on, J frees it all for the crane, which feels the whole weight. Green lights show where to hook it so that it hangs level. Press N at a foot over its place and lower the hook: it lines up and bolts itself down. For steel frames, towers of wind turbines and power lines, machines on their frames and more
- Assembly stands for bridge spans of 6, 12 and 24 m and for frames of the steel hall

**New: planning and placing**

- Eight ready-made plants in the site planner: wind turbine, solar field, coal power station, switchyard, oil field, truck loadout, haul loadout, mine and steelworks. Build one piece by piece, or press "Build it for me" (F6, page Site)
- Quick placing: in CZ Site Build's view a part goes straight to its place at the right height, no crane needed. F6, page Options, "Placing from the building view". It stays "By crane" until you change it
- Taco Valley can be set up in parts, or as a small version of 226 pieces for slower computers (F6, page Site)

**New: doors**

- The door in a wall swings open when you come near, the truck door goes up. Hold O beside one to switch it to manual. Needs the folder cz_site_build_pack_code from CZ Site Build; without it the doorways stay open as before

**Changed**

- Faster on big sites: steel that lies still and makes no sound is left out of the game's sound step
- Windows are open frames you can look through. The game draws no clear glass on building pieces
- In a machine there is no card and no coloured light round a piece any more. Step out and they are back
- "Build it for me" tells you when the ground is not level enough, before anything is paid
- A column on a loose floor piece: the card says that a floor carries nothing until it lies on beams
- The page Options is in three groups. The kit says so when CZ Opti is not running and the site is big

**Fixed**

- What was bolted could lose its bolts when a save was loaded after some seconds in the main menu
- A stair stayed in the air when the floor under it was gone
- A piece bolted from more than a hand away could drop for a second before it was put in its place
- Setting up a layout: a piece that got stuck at the delivery place is ordered again

**For map makers**

- A line "# part: NAME" in a layout file begins a part that can be set up by itself; "# small part: NAME" also puts it into the small version

**Good to know**

- The versions between 1.2.26 and 1.2.37 were test builds. Saves and settings carry over. No piece was removed or renamed

## 1.2.26, with Grid and Contracts 1.2.26

**Fixed**

- Buildings with 4 m bays and more than one floor stand straight. The small floor with the stair opening had no room for the columns in the middle of its long sides. It pushed them up to 24 cm aside, and all that stood on them, so "Build it for me" came out crooked. The other 8 x 4 m pieces have that room now too
- Is one of yours crooked? Take down the parts from that floor up and set them again, or have the plan built anew

**Changed**

- The zip holds the folder "mods" and the manuals, nothing else to run. Drag "mods" onto your Dirt Town folder

## 1.2.25, with Grid and Contracts 1.2.25

**New**

- "Build it for me": a site plan can be built for you, bolted and all. F6, page Site, beside the plan. The host pays each piece at its price. A building or hall needs ready-made foundations, or your own concrete under its first anchor plate; a bridge needs its piers
- Layouts: save a site as a text file and set it up again, on the same map or another one (F6, page Site)
- Taco Valley 2, a new showcase map: 18 places where every part of the kit is set up and running. In the same zip
- Heavy machines, high voltage towers and wind tower sections have four lifting eyes beside the one in the middle

**Fixed**

- Windows Defender flagged stl_steel_code.dll of 1.2.21 as Trojan:Win32/Wacatac.C!ml. The one Windows call that was new in 1.2 is gone, and both DLLs say in their properties who made them and where the source is
- Lifting eyes sit on their part. Some hung in the air, on the hall roof and the high voltage tower most of all
- A bin standing on its legs was at times drawn many times its size, somewhere on the site
- Wind turbines: the head no longer flicks between two directions
- A bolted piece with nothing under it, such as a pipe on a bridge rail, hangs still. It used to jitter
- A part that was just set down in its place is held still until CZ Site Build has it. A wall with a doorway fell over
- High voltage cross-arm: an insulator for each of the three wires on both sides
- Foundations go 1 m into the ground, so no edge hangs over a slope. Fittings that floated beside the turbine footing are back on it, and so are ladder cages, lamps, plates and other small parts that touched nothing
- Steelworks and coal press: under a roof the chimney goes out through it, and the smoke starts there
- Hall: the slot between the wall and the eave beam is closed once the beam is bolted
- Conveyors climb evenly to a machine. The coal press takes its gravel lower down
- Large sites: the truck scale and the log processor no longer stop working for good

**On trial, off until you switch it on (F6, page Options). Save first, and tell us how it goes**

- Bolted parts move as one: lift a bolted bay with a crane, carry it and bolt it down somewhere else. What nothing holds any more falls, and no longer stays in the air
- Chain points only on loose parts: for big sites, which lose frames while somebody holds chains

**For modders and map makers**

- STLG_StoreV1 and stl_grid.store() list every tank, container and stockpile with what is in it and how much
- stl_grid.find() finds the nearest piece of a kind. stl_grid.sent() lets a script go on while a piece settles. Pieces a map sets down are pinned by themselves
- While a layout is being set up, no script can order pieces in between

**Good to know**

- The versions between 1.2.21 and 1.2.25 were test builds. Saves and settings carry over. No piece was removed or renamed

## 1.2.21, with Grid and Contracts 1.2.21

**Building**

- You bolt the piece you look at, and it lights up
- Site plans: pick a building, hall or bridge, see the parts it takes, and have it marked on the ground
- 45 degree pieces, 4 m bays, ramps to drive up, sloped roofs and half floors for the steel frame
- Tag lines (H): hold a line on a hanging piece and walk its end into place
- Three levels of bolting: easy, normal, hard

**Concrete (with CZ Concrete Works)**

- Pour your own foundations. Green boards and posts are 20 cm high, orange ones 30 cm
- Pour floors and walls in the steel frame: floor forms with blue edges, wall forms with red ends
- In the building view forms go to their places by themselves

**Sound**

- Impact wrench, machines, generators, turbines, loadout horn, scale beep, wind and a bird now and then
- Acoustic walls and sound barriers that muffle what is behind them. Volume in the menu

**Site and machines**

- Loadout, gates and truck scale for haul trucks of 100 to 400 t
- Machines under a bolted roof work better
- Turbine transformer and pole transformer; high voltage towers hum and spark
- One menu on F6: guide with thirteen chapters, site, crew, options and all keys

**For other mods**

- Add-ons: pieces, places and machines from a text file, no code. A code interface for the rest

**Speed**

- Sites load faster, bolting and drawing cost less, and the settings file is written in small steps
- modloader.log says once a minute what the kit costs

**Changed**

- F6 opens the menu. Crew, build cards and guide are in it; Shift+F7 and F9 are free again
- No released piece was removed or renamed. Saves carry over

## 1.1.0, with Grid and Contracts 1.1.0
- Fixed: the key that hides the build cards. It was F7 for some and Shift+F7 for others, F7 clashed
  with CZ Site Build, and cards once hidden stayed hidden for good. It is Shift+F7 for everyone
  now, and the cards come back at every start of the game
- The boards, the loader signal and the water wheel can be bolted, for Grid and Contracts 1.1.0
- Five new bridge pieces: through truss with braces, cable mast, footbridge with stair towers
- Steel frame: 14 pieces for buildings of any size, up and sideways, on an 8 m grid
- Floors and roofs are bolted at all four edges and need a beam on all four sides
- Bridge lamps can be bolted beside guard rails, side arches and truss sides
- Lettering, ladders, lamps and other small details on many older pieces, marked foundations
- The plant tower is braced at its sides only, so a truck can back in under it
- 13 menu tabs instead of 23. The dump hopper, its base and the grizzly were for looks only and are
  no longer sold. Those in your saves stay
- The mine shaft was rebuilt: a real deck, ropes from the shaft over the wheels to the winder
- The raised conveyor stands on four small footings and four legs
- The headframe has a chute for conveyors
- Tips and feeds: small lumps hop along the wall while they work, no big dust clouds
- The bolting code needs much less time on large sites
- Fixed: a beam bolted at one end could fall when the crane let go of it early. Bolted pieces are
  now held until the game has fixed them
- With Grid and Contracts: quarry and sorting machines, a working mine shaft, manufacturing, truck
  scales with targets, message and dispatch boards, loadout bins that fill trucks, a shift board,
  a water wheel, smoke over working machines, and a survey trailer to find oil in its own folder
  stl_survey. See NEW IN 1.1 in README_GRID.txt
- Saves carry over

## 1.0.0 - first full release, with Grid and Contracts 1.0.0
- Fixed: bolted pipe joints were lost when a save was loaded. Pipelines from earlier versions come
  back bolted the first time you load
- Conveyor joints are smooth curves
- The load runs over a joint on every player's screen
- No pieces removed or renamed; saves carry over

## 0.20.0 - beta
- Guests bolt and unbolt with N, like the host. Everyone sees the same bolts and cards
- F6: the host's list of players and what each may do. Kept for each player
- Pressing N while the build cards are hidden says so. New installs hide them with Shift+F7,
  since F7 is also a key of CZ Site Build

## 0.19.1 - beta
- The pipes are back in the Oil tab, no longer mixed in with CZ's own Pipes tab
- The kit's water pieces have a tab of their own: Water plant

## 0.19.0 - beta
- More detail on almost every piece: buildings, bridges, towers, tanks, mine plant, site access
- Flywheels, winder drum and hoist wheels turn while the add-on gives them power
- Bolts bridge pipes to guard rails, and the coal press
- The bolt key and the Bolting wrench work on the add-on's pipe joints

## 0.18.0 - beta
- Bolts the oil machines of the add-on
- Conveyor spans and the inclined conveyor link to the add-on's conveyor sections

## 0.17.0 - beta
- Bolts the street lights
- No bolt card in the way beside finished pieces
- Conveyor spans can lie on the ground. The light mast is wired and has glowing glass
- More detail on the generator, transformer, busbar, switchgear, pump, crusher and conveyors

## 0.16.6 - test build
- Bolts the wood chipper and the stacker

## 0.16.5 - test build
- Fitted foundations for the transformer, busbar, switchgear, generator, pump, winder, hopper,
  fuel tank and light mast. The equipment pad still works
- The bolt card says the real name of a piece
- The menu is in building order

## 0.16.4 - test build
- Bolts the medium line poles and the medium transformer

## 0.16.3 - test build
- Fixed: with about 40 pinned pieces or 30 half-bolted ones, the rest were forgotten
- Bolts the pieces of the coal power station

## 0.16.2 - test build
- Round flanges on the wind turbine and water tank: no more square plates
- The rotor bolts at its hub, once, not at the blade tips
- The transformer has low side terminals

## 0.16.1 - test build
- Bolts the pieces of the Grid and Contracts add-on

0.16 - test build
- New: Bolting wrench, so guests can bolt (Access tab)
- No pieces removed or renamed; saves carry over

0.15 - first public release on Nexus (public test)
- Smoother roof panels, gable ends, hoppers, surge bin, scaffold stair and turbine blades
- New menu pictures
- In-game descriptions now match how bolting works (one end at a time)
- Deck pour forms are no longer sold, and the script that added them is removed.
  Use deck slabs. Pieces already placed in a save are kept.
