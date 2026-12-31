# Changelog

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
