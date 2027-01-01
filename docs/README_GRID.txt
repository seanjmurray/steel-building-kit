GRID AND CONTRACTS 1.2
An add-on for the Steel Building Kit, by Taco's Mods

Build power plants, string lines, run your mine plant on the power, take contracts, get paid.
Back up any save you care about first: this mod changes the site's money.

NEW IN 1.2
- You bolt the piece you look at, not the nearest one, and it lights up. See LOOK AND BOLT
- Site plans: choose a building, a hall, a bridge or a whole plant, see what it takes, and have it marked out on the
  ground. See SITE PLANS
- Foundations you pour yourself, with CZ Concrete Works. See POURED FOUNDATIONS
- 45 degree beams, walls, floors, roofs and rails, and bays of 4 m, on the same 5 m column (Angles and
  4 m bays tab). See ANGLES AND SMALL BAYS
- Ramps to drive up, sloped roofs, and floors half way up: short columns and sloped pieces for the same
  frame (Ramps and sloped roofs tab). See RAMPS AND SLOPED ROOFS
- Tag lines: take a line on a hanging piece and walk its end to where it belongs. See TAG LINES
- Bolting has three levels: easy, normal and hard. See HOW HARD BOLTING IS
- Poured floors and walls in the steel frame, and long boards for every foundation: formwork of its own
  for CZ Concrete Works. See POURED FLOORS AND WALLS
- Acoustic walls and a sound barrier that really muffle what is behind them. See SOUND
- High voltage towers hum and spark a little while they carry power
- Sound: impact wrenches, machines, generators, turbines, gravel into the bed, a horn when the truck is
  full and a beep when the scale has its weight. With a volume of its own. See SOUND
- Add-ons: other mods can bring pieces that bolt like these, and machines for your grid. See ADD-ONS
- Roofs that count: a machine under a bolted roof works better. See ROOFS
- One menu: press F6. It holds the site guide, your site at a glance, the crew, the options and the
  keys. It replaces F6 for the crew, Shift+F7 for the build cards, and F9. See THE MENU
- The site guide, in the menu: thirteen chapters, each with a drawing and steps that tick themselves
  off when your site has them
- For haul trucks of 100 to 400 t (Loadout and scales tab): a large loadout, 12 m between its posts
  and 9 m clear, with a 300 m3 bin; large truck gates that pour 8 m3 a second; and a truck scale 26 m
  long and 11.8 m wide. See LARGE TRUCKS
- Turbine transformer (Power plants tab): the turbine footing has a second, smaller place for it.
  Bolt it there and the line comes down to it, and not to the tower 9 m up. Footings you already
  have get the place too. The old wire box on the tower is gone; without a transformer the line still
  works and runs into the tower
- Pole transformer (Power lines tab): hang it on a bolted wooden pole. That pole then reaches
  machines 70 m off, and not 40. Set one every few poles
- Large sites load faster and run lighter. modloader.log has a line a minute that says what the kit costs
- The refinery's flare burns orange and yellow, and licks in the wind
- Tank containers and the skid fuel tank have a chain eye at each of the four corners
- The jaw crusher and the screen raise dust only while there is rock to crush
- A floor or wall hung a quarter or half turn round now gets its first bolts at the edge you stand at.
  Before, they could go in at another one
- Ladders are solid: you no longer walk through them
- Wind turbines turn into the wind. Flags, smoke and flames follow the same wind, which wanders slowly
- Getting out of a machine on a bridge sets you on its deck, and not on the ground under it. For now
  in single player and for the host
Dirt tipped on a bridge deck still falls through: the game keeps soil as one height for each spot of
ground, so there can be none on a deck with room under it.

THE MENU (F6)
Site guide   How everything works, step by step.
Site         Power, income, what needs attention, and every site plan: open one from anywhere.
Crew         Host: click what each player may do: nothing, bolt, or bolt and unbolt.
Options      Build cards, cables, lights, income, contracts, oil, water, coal. The host's count.
Keys         Click a key and press the new one, with Ctrl, Alt or Shift if you like. Esc leaves it.
             A red line warns when one of your keys, or another mod's, is the same.
Keys you had chosen for F6, Shift+F7 or F9 start afresh; the others stay as you set them.

LAYOUTS (F6, page Site; host only)
Save a site as a text file and set it up again, on the same map or somewhere else. For map makers, for testing,
and for sharing a build.
1. Save this site: everything that stands is written to mods\stl_layouts\site_MMDD_HHMM.txt
2. Send the file, or put it in your map's download. It goes into mods\stl_layouts, or as steel_layout.txt into the
   folder of any mod
3. Open the menu again. Each layout has two buttons:
   Build in its place      where it was saved. For the same map
   Build in front of me    on flat ground, ahead of where you look
   A layout made of parts, such as Taco Valley, has a button for all of it, for its small version, and for each part
It is free of charge, and pieces that stand there already are left alone. Stay on foot while it works: some hundred
pieces a minute. Stop keeps what came. Everybody needs the mods whose pieces are in it. Bolted pipe joints are
saved too; piles of soil, vehicles and the settings of boards are not. You may write or change the file by hand:
piece, x, height, z, turned in degrees. "# part: NAME" begins a part that can be set up by itself, "# small part: NAME" one
that is also in the small version.

LARGE TRUCKS
Build it like the small loadout: footings, legs with a crane, the bin on top. Lead conveyors to the
yellow mouth; the bucket lift needs a wooden line pole and 0.6 MW. Then set a LARGE truck gate for
each material anywhere within 18 m: it goes to its place by itself. The small gates do not fit this
bin, nor the large ones a small bin. A large stacker takes both sizes. Press \ beside it to choose the load, up to 400 t. The first
truck may get a few tonnes too much, after that it knows when to shut. The large scale works like the
small one: set a scale board or a loader signal within 15 m of its edge.

LARGE STACKER AND TRUCKS
Stop a truck with its bed under the end of the boom: the stacker stops heaping and fills the truck. It
needs a truck gate for the material. Without one of its own it borrows an idle one from a bin within
90 m, which goes back when the truck leaves. No gate at all: it holds its load and says which it needs.
Press \ beside the stacker to set the load and what it does when the truck pulls away:
  Trucks, then heap   it heaps on the ground again
  Trucks only         it stops, and so do the belts that feed it
  Heap only           it takes no notice of trucks
The tower base (Quarry and conveyors tab) lifts the boom to 12 m, over the biggest trucks. Lead a pit
ramp conveyor up to it, then bolt the stacker on top.

POWER THAT RUNS OUT
A line that does not reach the grid office shares what its own generators make: the smallest machines
first. What is left without power stands still, says so when you stand beside it, and is named in the
menu under Site. A conveyor feed tells you which machine on its belts has none.

LOOK AND BOLT
Look at a piece, with the middle of the screen, and press N. The piece lights up:
     Green    ready: N bolts it         Amber    its place is not here yet: set it closer
     Blue     bolted here: N takes the bolts out
     White    small boxes on the bolts this press works on: the end or edge you look at
The mod learns where the game's camera is each time you play: turn round once on foot and it has it.
Stand within 6 m of that end. What still needs bolts goes before what is finished, so a wall that
stands does not hide the beam in it. Mats, scaffolds and pipe joints are picked by looking too.
B still limits the key to one kind of piece. To have the nearest piece as in 1.1, set "aim" to "near"
in this mod's settings.

TAG LINES
Stand on foot under a hanging piece and press H: you hold a line that is tied to its nearest end.
  Walk away or round it   that end comes with you: this turns the piece, and draws it over its pad
  Stand still             it holds, and the swing dies down
  Step closer             the line goes slack and the piece hangs straight again
  H again, or 22 m away   you let go. It comes off by itself when the piece is bolted
The line only pulls sideways, with a tenth of the piece's weight at most; the crane keeps the height.
Two players can take one end each. Guests can too, when the host lets them bolt.

SOUND (F6, Options, Sounds of the kit)
Off, Low, Half, Normal or Full, only for you and beside the game's own volume. For anything between, set
volume = 0 to 100 in mod_configs\stl_grid_code.ini. Sounds come from where they are made and fade with
the distance; they stop while the game is paused or behind another window.
They are plain files in mods\stl_grid_code\sounds. To use one of your own, replace it under the same
name: a 16 bit .wav. No sound at all? Look for "sound" in mods\modloader.log.
Walls keep sound in. A plain steel wall takes away half of it, an acoustic wall (Steel buildings tab, and
4 m wide in the Angles tab) seven eighths, and it sounds dull behind it. The sound barrier (Site gear tab)
does the same without a frame: set one down, the next goes to its end, straight on or round the corner.
One you set down within 80 cm of its place beside another moves into line by itself, also off the crane.
Close all the sides toward you. What is higher than the wall is heard over it.
Birds and wind have a switch of their own. A bird calls now and then, never in a loop, and none beside
running machines.

ADD-ONS
A mod with a file steel_addon.toml adds its own pieces to this kit. Install it like any mod, next to the
kit. Everyone in a session needs the same ones. If something in it is wrong the game tells you and the
rest goes on working: report it to whoever made the add-on.
Making one takes no code. The guide, a working example and a checker are on the mod's page.

HOW HARD BOLTING IS (F6, Options, Bolting)
The host sets it, and it counts for everyone. Change it at any time: what is bolted stays bolted.
  Easy     pieces snap from farther away, and one press bolts all of a piece
  Normal   each end or edge by itself, as before
  Hard     a piece bolts only where it belongs: within 0.4 m to the side, 0.6 m up or down and 8
           degrees. If not, it is lit amber and the card says what is left: "Move it 0.8 m left, turn
           it 14 degrees right". Then every corner is bolted by itself. The white box is the one your
           press works on: look at another corner to do that one first. The first bolt holds the
           piece, so the crane can let go. An end counts as bolted when all its corners are

ANGLES AND SMALL BAYS (Angles and 4 m bays tab)
Everything here goes on the 5 m column and mixes with the 8 m pieces. Heights are the same.
  4 m             beam, walls, door, guard rail; floors and roofs of 8 x 4 and 4 x 4 m
  45 degrees      beam, walls and rail across an 8 m bay (11.3 m) or a 4 m bay (5.7 m)
  Corner floor    half a bay, cut from corner to corner. It needs a beam on both straight sides and the
  and roof        45 degree beam. Two of them fill a whole bay
A long side of 8 m takes one 8 m beam, or two of 4 m with a column between them. Before you bolt a
corner piece or a floor with a stair opening, turn it the way you want it: of the ways it fits, it
takes the nearest. Ready-made bays of all sizes click together edge to edge. Column anchor plates click
4 or 8 m apart.

RAMPS AND SLOPED ROOFS (Ramps and sloped roofs tab)
Everything here fits the 5 m column and the 8 m beam. One bay of 8 m rises a quarter of a storey, 1.25 m:
gentle enough for loaded trucks. Four bays make a storey.
  Short columns   1.25, 2.5 and 3.75 m. They stand where a column stands, also on top of one. The usual 8 m
                  beams, floors and roofs go on them: a floor half way up, or a landing in a ramp that turns
  Ramp            1. Lay bays or anchor plates under the whole ramp.  2. Set short columns 1.25, 2.5 and
                  3.75 m high, 8 m apart, then a 5 m column.  3. A beam across each pair.  4. The ramps,
                  lowest first: it starts on the floor by itself
  Drive-on ramp   from the ground onto a ready-made bay
  Sloped roof     needs a beam across at both ends, the high one a quarter storey up: put 1.25 m columns on
                  the 5 m ones there. From both sides it makes a pitched roof; the ridge cap closes the top
  Closing it      sloped beam and sloped side wall for the sides, low wall for the quarter storeys between
Turn a sloped piece the way it is to rise before you bolt it: of the ways it fits, it takes the nearest.
A sloped roof over a machine counts as a roof. The site planner does not draw these pieces yet.

SITE PLANS (Planning and foundations tab)
1. Set a site plan board where the job begins. Stand before it so that you can read it: the building
   goes up behind it, 4 m from the board.
2. Press \ at the board. Take a ready design or choose your own:
     Building    1 to 4 bays of 8 or 4 m each way, 1 to 3 floors, square or with its corners cut
     Hall        14 m wide, 1 to 8 bays of 6 m, empty or for a steelworks, workshop or coal press
     Bridge      1 to 4 spans of 6, 12 or 24 m, 6 or 12 m wide
     Plants      ready to run, on foundations of their own. Each needs level ground, metres across x deep:
       Wind turbine         34 x 9     up to 3 MW
       Solar field          36 x 22    2.4 MW by day
       Coal power station   91 x 41    25 MW. Bring fuel to its bunker, then it starts
       Switchyard           53 x 9     between a tower line and the medium line
       Oil field           100 x 23    two wells, tank, refinery, depot and their pipes. Set it where there is
                                       oil. When the derricks have drilled, put a pumpjack in place of each
       Truck loadout        47 x 46    tip, belt, bin, truck scale with its board
       Haul loadout         63 x 62    the same for trucks of 100 to 400 t
       Mine and steelworks  58 x 57    shaft, sorter, steelworks in its hall, workshop, precast plant
     "Grid office: Yes" adds the office that pays you. "Runs by itself: Yes" adds generators and an office;
     with No the plant waits for your own line. For water power there is no plan: it needs your river
   The drawing shows green what stands, amber what comes next. Under it: every piece with how many
   you have, what is still to buy, the heaviest lift and the concrete to pour. "3 ready" means your
   own workshop or precast plant has three in stock.
3. The plan is on the site at once, for all players:
     White paint   the edge of the floor to pour, or the piers of a bridge. A cross for each column
     Cones         stand outside the corners and columns, on the ground as it is
     Build view    in CZ Site Build's view from above, the next pieces show in amber light. "All of it"
                   shows the rest in blue. On foot you have the paint, the cones and the planner's drawing
4. Lay the first foundation in the paint. The plan then moves to that foundation, so it need not be
   exact. Crane and bolt what is lit. Each piece is ticked off when it is bolted, and the next step
   lights up. When all of it stands, paint, cones and light go away.
Move the board and the plan moves too, until its first foundation lies. Several boards may stand on
a site. A wall may be a window wall, a glass wall or a door: it counts all the same.
The paint follows the ground with "extended luau" on
in the Mod Loader's settings, as for CZ's trucks. Without it the paint lies level with the board.

BUILD IT FOR ME
The host can have a plan built: F6, page Site, beside the plan. Each piece costs what it costs in the menu, and they come
bolted. A building or a hall needs ready-made foundations in the plan, or your own concrete with its first anchor plate
set. For a bridge, pour the piers first.
A plant needs level ground. The kit tells you when it is more than 0.8 m off; press again to build anyway.

POURED FOUNDATIONS (Planning and foundations tab)
Instead of a ready-made base you pour a floor, lay an anchor set on it and crane the machine on.
1. Make a level form, 20 or 30 cm high. The foundation boards of this kit are 5, 8, 9 and 13 m long
   (Forms for poured concrete tab). Every height has its colour, and its own post in the same colour:
     20 cm  green       30 cm  orange       25 cm  blue, for floors only       4.2 m  red, for walls
   Set down one board. In the building view the next one goes to its end, round the corner or straight
   on, and the posts go to the corners. Only one colour in a form: boards and posts of two heights do
   not join. CZ's own posts and boards of the same height do. Put rebar in if you like. Pour it full
   and let it set: two minutes. Press K.
2. Lay the anchor set on the concrete:
     Small 1.4 m         line poles, street lights, loader signal, big flagpoles   2 x 2 m
     Boards 4.4 m        message, dispatch, shift and scale board                  5 x 2 m
     Medium 4 x 7.2 m    generator, fuel tank, pump, transformers, switchgear,     5 x 8 m
                         winder, light mast, both stackers, wind turbine
     Large 7.7 x 8 m     coal press, sorting station, sales silo, oil tank, solar  9 x 9 m
     Works 7.8 x 11.6 m  steelworks, workshop, precast plant                       9 x 13 m
     Hall plates, pair   the 14 m steel hall, one pair every 6 m                   16 m wide
   The last column is the concrete to pour. One machine to a set.
3. Crane the machine onto the set and press N. It works as on a ready-made base.
A floor of 9 x 13 m, 20 cm thick, takes 23 m3: three trucks. The site plan board counts the boards.
Our mod cannot tell whether there is concrete under an anchor set, so nothing stops you from laying one
on bare ground.
The ready-made bases stay, for saves you have and for players without CZ Concrete Works.

POURED FLOORS AND WALLS (Forms for poured concrete tab)
For the frame of 8 or 4 m bays, in place of a steel floor or wall. Needs CZ Concrete Works 1.2.5 or newer.
A floor:
1. Bolt the beams on all four sides, as for a steel floor. Crane a floor form onto them and press N at
   both ends. 8 x 8, 8 x 4 and 4 x 4 m. Several side by side make one large floor.
2. In CZ's building view take "Floor 25 cm edge" and point at the sides of the form: each goes to its side
   by itself, also where a steel floor or roof lies beside it. Then a "Floor 25 cm post" on every corner:
   boards first, posts last. They join as you set them down. No boards where two forms meet. The green
   and orange Base boards are for foundations on the ground and do not fit a floor. CZ's card says
   "Closed form"; a red frame shows what is still open.
3. Add rebar if you like, and pour from a pump. An 8 x 8 m bay takes 16 m3: two trucks and a bit.
4. When it is hard, K takes the form and the boards away. The floor is 25 cm thick and level with the
   steel ones beside it, so walls and columns go on as before.
A wall, 30 cm thick, between two columns:
1. Before the beam goes on: four wall posts, two wall end forms, and a wall form on each side. In the
   building view each goes to its place between the columns.
2. Pour from a pump, let it set, press K, then crane the beam on.
Cut corners, stairs and sloped floors stay steel. A poured floor does not count as a roof for a machine.
If a piece will not join, set it down again: it joins when it leaves your hands within 30 cm of its place.

ROOFS
These machines stand in the open. A bolted roof over the whole machine makes them better:
     Steelworks          15 % more steel from the same ore
     Coal press          25 % faster
     Mine shaft winder   25 % faster
Roof, glass roof and floor of the 8 m frame count, and the roof of the 14 m hall. Unbolt the roof and
the gain is gone. Nothing gets slower without one. The steelworks is 9.2 m high: it fits the 14 m
hall. The winder fits one bay of the 8 m frame.

NEW IN 1.1
- The survey trailer: oil has to be found now. See FINDING OIL
- For quarries: a tip for haul trucks, a sorting station, a sales silo, a large stacker
- Conveyor sections of 24 m, and a ramp that climbs 4 m
- The mine shaft works, and its pieces fit together. They were called headframe
  before. With a running winder it hoists rock and ore
- Manufacturing: a steelworks, a workshop and a precast plant make building parts of what you
  dig. See MAKING YOUR OWN PARTS
- A truck scale with a digital board you can read from the cab. See TRUCK SCALE
- A water wheel: power from any river, no drop needed. See WATER WHEEL
- A loader signal: set a tonnage, it counts down and flashes when the truck has it
- Message boards you write on, dispatch boards that point the way, beacons. See SIGNS
- A location beacon you can name. Dispatch boards send trucks to it
- Smoke, steam and dust over machines, only while they really work: steelworks, workshop, precast
  plant, generator, crusher, screen, coal press, sorting station, stackers, tips, silo and more
- A wind turbine has a box for its cables, on the side the line comes from
- Names, lamps, ladders and other small things on many machines
- Loadout bins with truck gates: conveyors fill the game's own trucks. The surge bin and the large
  stacker can do it too. A bulk box for flat beds. See LOADOUT
- A shift board: loads, tonnes, belts and money since you started the shift
- Bridge lamps with their own solar panel
- Flagpoles with flags that wave in the wind: American, Taco's Mods or plain, 8 m. The big 14 m ones are
  craned onto a base, a roof, a floor or the peak of a roof truss and bolted. See Scenery
- contracts = no, in the settings, hides our contracts and orders if you use another contracting mod
- Guests may choose what a sorting station and a plant do, if the host lets them bolt
The building menu has 13 tabs now, each in the order you build. Only the dump hopper with its base
and the grizzly, which just stood there for looks, are no longer sold. Those you have stay.

NEW IN 1.0
- Bolted pipe joints stay bolted when you load a save. Pipelines you already have come back
  bolted by themselves the first time you load with this version
- Conveyor joints are smooth curves: belt, frame and side guards follow the bend, and the load
  runs round it

NEW SINCE 0.10
- Guests bolt with N like the host, and everyone sees the same bolts, joints and fuel levels.
  The host decides who may, in the menu (F6), under Crew
- Pipe joints are bolted by hand: stand where two ends meet and press N.
- Bridge pipes hang on the guard rails of your bridges
- Coal is made, no longer bought: the coal press makes it from gravel and crude oil
- Scenery tab: 35 pieces, from site cabins and fences to workers, a gate that lifts and flags
  that move
- More detail on nearly everything. Flywheels, fans, drums, rollers and hoist wheels turn while
  they have power, warning lights blink, windows are lit
Everything you built stays where it is. Coal boxes keep what is in them; new ones come empty.

NEEDS
- Dirt Town game build 8bc760ee0dcf, Dirt Town Mod Loader, CZ Site Build
- Steel Building Kit 1.2.48 (in this zip)

INSTALL
1. Close the game. Drag the folder "mods" from the zip onto your Dirt Town folder.
2. Everyone in a multiplayer game needs the same version.

START SMALL
1. Place a Grid office (Power lines tab).
2. Set a wooden line pole footing within 40 m of it. Crane a line pole onto the footing, bolt it with N.
3. Within 40 m of the pole, place a solar footing, crane a solar table onto it, bolt both ends.
4. Stand beside the office. The card shows power and dollars a minute.
5. Press ] and [ to turn the pages: what needs attention, contracts, orders. They work anywhere.

THREE CLASSES OF LINE, EACH WITH ITS COLOUR
  Low     green    wooden poles   60 m apart    solar, generators, all plant
  Medium  orange   steel poles    100 m apart   wind and hydro turbines
  High    red      towers         150 m apart   coal power station
A machine takes a cable from a pole of its class at most 40 m away. Cables appear by themselves.
A pole has room for twelve cables. A large machine takes three, a small one takes one. When a
pole is full, set one more beside it.

BUILDING A GRID, STEP BY STEP
1. Line: set the first footing by the plant, the others toward where the power goes. With CZ's
   snapping on, each footing turns to face the line. Crane the poles on and bolt them.
2. Plant: within 40 m of a pole of its class.
3. Step to another class, only if you need one:
   High to medium: the switchyard foundation. Red end to the towers, orange end to the poles.
       In a row on it: busbar gantry, power transformer, switchgear
   Medium to low: the medium substation foundation. Orange end to the steel poles, green end to
       the wooden poles. In a row on it: line gantry, medium transformer, low voltage cabinets
   Each end needs its line within 40 m. The transformer alone works too, with less power.
4. Office: within 40 m of the biggest line you have.

HOW MUCH YOU CAN SELL depends on the line the office hangs on:
  Wooden poles 3 MW     steel poles 12 MW     towers 60 MW
Two poles at least, or it counts as wooden. The office takes the biggest line in reach by itself.

HOW MUCH A TRANSFORMER CARRIES
  Medium transformer   6 MW, 3 more with the gantry, 3 more with the cabinets
  Power transformer    20 MW, 10 more with the busbar, 10 more with the switchgear
Several side by side add up. So the short way to sell a coal station: hang the office on its
tower line. No transformer needed.

THE COAL POWER STATION (Coal station tab)
Set the foundation on level ground. Crane each piece near its marked place and bolt it with N:
  furnace block, upper boiler, steam drum      one on top of the other
  coal feeder                                  at the end of the foundation, beside the furnace
  ash filter, then the stack in three lengths  behind the boiler
  steam turbine and generator                  in line, along the front
  steam main                                   between the boiler and the turbine
  cooling tower                                at the far end
Heaviest lift: 38 t. Highest lift: about 25 m. Set the fuel bay before the crane leaves.
- A tower within 40 m of the generator takes the power away.
- Beside the station a card says what is missing, how hot it is and how long the fuel lasts.
- It lights by itself when there is fuel. Full steam takes two minutes. Press \ beside it to
  shut it down or light it.
- Without a running pump station within 80 m it makes half its power.
- It makes only what is used or sold.

FUEL FROM THE GROUND: THE FUEL BUNKER
- Set it within 20 m of the hopper of the coal feeder. It has no floor: what you tip lies on the
  ground between the walls, and the station digs it away as it burns. It never digs below the
  level the bunker stands on.
- Duff, the litter of the forest floor, burns best: 25 m3 last 10 minutes at 25 MW.
  Topsoil gives less than half of that. Gravel, sand, clay and rock do not burn.
- Beside it a card shows how much there is, and what is in the way.
- It is burned before the coal boxes. The boxes stay as a reserve, or if you have no duff.
- To burn other materials, change "fuels" in the settings: a name and the MW minutes in one m3.
  To try the bunker on a map without duff:   fuels = duff 10, topsoil 4, dirt 4
- It needs "extended Luau" in the Mod Loader's settings, which is on by default.

FUEL FROM TREES: THE LOG PROCESSOR (Coal station tab)
1. Set the lane on level ground. Crane the processor onto the slab beside it and bolt both ends.
   It needs a wooden line pole within 40 m and 0.8 MW, on a line that reaches the grid office.
2. Drag a felled tree in and drive on through. The log should lie along the middle.
3. Get out of the lane. Beside the machine press \ to cut it up.
The ground opens under the log for a few seconds and closes over it, up to four times, until the
lane is clear. It will not start while a machine or a person is in the lane. Everything loose in
the lane goes with the log.
- With a coal box on the table beside the machine, the wood goes in the box.
- Else, with a finished power station within 80 m, it goes straight to its furnace.
- Else it is sold, $150 a m3.
If the log comes back up, the card says so and nothing is made. Please send the log file then.

QUARRIES (Quarry and conveyors tab)
Everything links with conveyor sections: two ends within 5 m. All of it needs a wooden line pole
within 40 m.
- Haul truck tip: like the conveyor feed, 18 m wide, and it empties much faster. The biggest trucks
  fit between its walls.
- Pit ramp conveyor: 4 m up over 12 m. Several in a row bring a line out of a pit.
- Sorting station: the belt goes in at the back. One class leaves ahead, at the yellow chute, the
  rest at the side, at the grey chute. Stand beside it and press \ to choose what goes ahead:
    Ore     everything that is not stone or soil
    Stone   rock, gravel, sand, moraine, asphalt, concrete
    Soil    dirt, topsoil, duff, clay
  Put two in a row to split three ways. Each side needs a stacker or a silo at its end, or that
  material stays in the tip.
- Sales silo: sells what the belts bring, 90 m3 a minute at most, for 75% of the price at the
  game's own station. No truck needed. "ore_pay" in the settings changes the percentage.
- Large stacker: 16 m boom, heaps up to 7.5 m high. Load trucks from the heap, or keep a reserve.
A good first quarry: tip, conveyor, sorting station on Ore. Ahead: a sales silo. Side: a large
stacker. With a jaw crusher within 20 m of the tip the rock comes out as gravel.

LOADOUT: FILLING TRUCKS FROM CONVEYORS (Loadout and scales tab)
A conveyor fills a bin, and the bin fills the trucks that stop under it: the game's own dump trucks
and any other with a load bed.
1. Set the footings on level ground. Trucks drive through between the yellow marks: 6.4 m wide,
   5.7 m high. Crane on the legs with the bucket lift, then the bin. Bolt each with N.
2. Lead a conveyor to the yellow mouth at the side. A wooden line pole within 40 m gives it 0.4 MW.
   It holds 80 m3. Different materials may go into it: it keeps them apart, and gives each truck
   only one of them.
3. Set a truck gate for the material down anywhere within 12 m: gravel, sand, rock, dirt, topsoil or
   iron ore. It is a small cabinet, goes to its place beside the bin by itself and needs no bolts.
   Set down one for each material you send there: the bin uses the one that fits.
4. Stand beside the bin or its cabinets, or sit in the truck, and press \ to set the tonnes for each
   truck. Without a load set it fills to the rim.
5. Stop a truck under the spout. It fills by itself after a few seconds and stops at your load, give
   or take a tonne or two. The bed must be empty or hold the same material, and be let down.
   The board on the front shows the tonnes: amber while it fills, green when it is done.
CZ's code takes a price for what it pours and this mod pays it back at once, so the balance may move
for a moment. What comes out of your bin costs nothing.
A truck gate works the same way at
- a surge bin (Mine and crushing tab): on a plant tower, filled by the inclined conveyor. Drive in
  from an open end of the tower. 40 m3, no power needed.
- a large stacker: set the gate down under the end of its boom. The belt then fills trucks instead of
  making a heap. It keeps up to 60 m3 ready. Take the gate away and it makes heaps again.
Filling trucks needs the folders cz_site_build_pack_code 1.1.22 or newer (it pours) and
cz_chantier_autoroute with cz_silo_plant (to see how full the truck is). All are in the CZ Enhanced
Pack.
Bulk box: for a flat bed without sides. Crane it on and stop under the bin, no gate needed. It
takes 16 m3 in half a minute; \ beside the bin sets its load. It empties by itself between the walls
of a tip, a feed or a fuel bunker, and beside a sales silo, steelworks or precast plant.

SHIFT BOARD (Signs and lights tab)
Crane it onto its base and bolt it; wooden line pole within 40 m. It counts from the moment you set it:
  LOADS and TONNES   what truck scales weighed and what loadout bins loaded
  BELT M3            what tips, feeds and mine shafts sent over conveyors
  EARNED             what your site earned, less what it paid for power and fuel
Stand beside it and press \ to start a new shift. It is kept with your settings.

TRUCK SCALE (Loadout and scales tab)
1. Set the scale on level ground. It is 6.6 m wide and has a ramp at both ends.
2. Set the base of the board beside it, 15 m off at most, the yellow line toward the driver. Crane
   the board on and bolt it. A wooden line pole within 40 m gives it power. The scale needs none.
3. Drive on and stop in the middle. Red light: weighing. Green light: done, drive on.
The board shows the load alone, without the truck: tonnes above, m3 below. Trailers count too. The
m3 are measured. The tonnes follow from the material when CZ's mod can name it, otherwise from
"scale_weight" in the settings, 1.6 t to a m3. Several boards may show the same scale.
Lines instead of numbers: no scale in reach, or CZ Chantier Autoroute is missing. It is part of the
CZ pack, and the weighing needs it. A machine without a load bed shows 0.0.

LOADING TO A TARGET
Stand on the scale or sit in a machine on it, press \ and choose the tonnes for each truck. Set a
loader signal within 15 m, where the loader driver sees it, with power from a wooden line pole.
Park the truck on the scale and load it there. The signal shows what is still to load:
  amber           go on
  amber flashing  nearly there, from 90%
  green flashing  that is it, from 97%
  red flashing    more than a tenth too much; the number is now what is too much
The green light of the scale board follows the target too. Without a target the signal shows the
weight. A load counts when the truck drives off.

SIGNS (Signs and lights tab)
Stand within 5 m, 2 m for a beacon, and press \. A window opens; click with the mouse. Walk away or
press \ again to close it. It has letters to click because typing would set off other mods' keys.
Boards need a wooden line pole within 40 m, beacons need nothing.
- Message board: three lines of 12 letters. Numbers that keep themselves up to date can go in the
  text: tonnes, m3, target, loads, MW. The first three come from a truck scale within 60 m.
- Dispatch board: choose a tip, feed, bunker, scale, heap, plant or the office. The arrow and the
  distance work themselves out, for a driver who looks at the board. They go in a straight line, so
  where the road goes another way, choose the arrow yourself. Below stands OPEN, FULL or CLOSED for
  tips and feeds, FREE or BUSY for scales. "The emptiest tip" sends trucks where there is room.
  "Only my text" makes it a plain sign.
- Location beacon: give a place a name of up to 9 letters, read from both sides. It then stands in
  the list of every dispatch board. Two with the same name get a number. Stand within 3.5 m to name it.
- Beacons: five colours. They flash always, when a machine near it runs, when a truck is on the
  scale, or when the target is reached. They look within 25 m.
Guests may set them if the host lets them bolt.

WATER WHEEL (Power plants tab)
Set its base on the bank, the blue edge over the water, crane the wheel on and bolt it. 0.5 MW from
0.4 m of water, less in shallow water, nothing when dry. Wooden line pole within 40 m.

MAKING YOUR OWN PARTS (Manufacturing tab)
Each plant is a base and a machine: crane it on, bolt it, wooden line pole within 40 m.
- Steelworks: lead a conveyor with iron ore to its yellow mark. A m3 of ore gives 1.5 t of steel. A
  sorting station set on Ore in front of it keeps the rock out. It holds 60 t.
- Workshop: takes steel from any steelworks within 60 m, no belt needed. Stand beside it and press \
  to choose: columns, beams, walls, stairs, roofs, bridge girders and rails, tower sections, pipes.
  Or let it sell the steel as it is, $600 a tonne.
- Precast plant: gravel and sand by conveyor, in any mix. Makes floors, bridge deck slabs, retaining
  walls and culverts. With a jaw crusher at the feed it can live on plain rock.
Finished parts wait in stock, up to 12 of a kind; the card at the plant shows how many. Take them in
the building menu (P) like any other piece: a few seconds after you set one down its price is paid
back. The marked bay is a good place to set them down for loading.
No iron on your map? A mine shaft whose belts lead to a steelworks brings some up.

THE MINE SHAFT (Mine and crushing tab)
Five pieces, in the order of the menu: footings, headframe legs and hoist deck on top of each other,
then the winder on its base within 40 m, with power from a wooden line pole. Lead conveyors from the
yellow chute at the footings to a stacker, a sales silo or a loadout. It hoists 3 m3 a minute, about
two thirds rock and one third ore, and never runs dry. Sort the two and sell the ore.

CONVEYORS (Quarry and conveyors tab)
1. Set a conveyor feed on level ground. It has three yellow chutes: at the back and
   on each side.
2. Crane conveyor sections end to end, 24, 12 or 6 m long, from a chute to the back of a stacker.
   Two ends within 5 m of each other link by themselves, round a bend or up a slope. The belt
   closes between them in a smooth curve. For the smoothest one leave 1 to 3 m between the ends.
   Beside an end the card says if it is linked.
3. Give them power: one wooden line pole within 40 m of any section serves the whole line and the
   stacker at its end.
4. Tip anything between the walls of the feed. The same material comes out under the stacker.
   It stops when the heap is about 4 m high: load it out.
A stacker within 40 m works without sections too, but slowly. The conveyor spans of the Steel
Building Kit link in the same way, on the ground or on trestles.
With several stackers in reach the material is shared between them.
Gravel: with a running jaw crusher within 20 m of the feed, rock, moraine, old concrete or dirt
comes out as gravel. With a running screen deck, a second stacker lays sand. Change "crush" in
the settings to crush other things. The mod must see gravel on the site once before it can make
it: tip a little in the feed if it asks for it.

OIL (Oil field tab)
1. Find a good place with the survey trailer, below, and set the well pad
   there. A place gives 0.8 to 3.2 m3 a minute, 2 on average. Rich and poor ground lie 100 m or so
   apart.
2. Crane the derrick onto the front of the pad, bolt it. It drills for 3 minutes and costs $5,000.
   Crane it away to the next well.
3. Crane a pumpjack onto the pad and bolt it. It needs a wooden line pole, 0.15 MW.
4. Run a pipeline: see PIPES below.
5. Pipe it to a tank. It holds 100 m3 of crude oil or fuel, never both. The red pointer on the
   side shows the level. A pumpjack with nowhere to send its oil stops.
Refinery: furnace and column on their foundation, 1.5 MW. Crude in at the brown end, fuel out at
the green end. It takes 4 m3 a minute and gives 90% of it as fuel. Keep the two lines apart.
Selling: a fuel depot pays $200 for a m3 of crude, $400 for fuel, and more the further it stands
from the well (crude) or the refinery (fuel), up to double at 600 m. You need a grid office to
get paid.
- By pipe: 10 m3 a minute. It leaves tanks on its line half full for your trucks and burners.
- By truck: put a tank container on any flat bed, 20 m3. Stop it under the arm of a loading rack.
  At the depot set it down between the yellow lines, or stop the truck there. It unloads in 40
  seconds.
Power: set an oil burner within 35 m of the middle of the power station. It takes crude or fuel
from a pipe or a tank container. At 25 MW it burns 4 m3 of crude or 3 m3 of fuel a minute. Oil is
burned before coal boxes.
Rack, depot and burner each need a wooden line pole within 40 m.

FINDING OIL: THE SURVEY TRAILER
Get it at the station, with the trailers, and tow it with the game's own truck.
1. Stop. Stand still for 5 seconds. It tells how much oil is there, and which way it gets better,
   seen from the driver's seat.
2. Drive 40 m that way and stop again. Two to five stops usually lead to the best ground close by.
3. Set the well pad there.
There is nothing to switch on. Every reading leaves a flag with its number, for all players. You see
the flags at the trailer and with a well pad in hand. The last 60 are kept. They count by position,
so they also show on another map.
A well pad says "Unknown ground" unless there is a reading within 30 m. You can still drill blind.
Wells you have drilled are not changed. To have the pad tell everything as before: prospecting = no,
in the settings.

WHERE THE OIL IS
Every map has a hidden oil map laid over it. Each corner of a 120 m grid has its own fixed value,
and the ground between the corners blends from one to the next. It depends only on the position:
the same for every player and every save, on any map. The shape of the ground does not matter.
  poor   0.8 to 1.4 m3 a minute    about 15% of the ground
  fair   1.4 to 2.0                about 38%
  good   2.0 to 2.5                about 29%
  rich   2.5 to 3.2                about 17%
Find the good spots with the survey trailer: see FINDING OIL. A well never
runs dry, and wells do not take oil from each other. An average well sold as crude by pipe earns
$400 a minute at the pad, twice that 600 m away.

PIPES (Oil field tab)
1. Crane pipe sections of 12 m and 6 m end to end, up to the coloured pipe ends of the machines.
2. Where two ends are within 5 m, stand between them. The card says "Lined up". Press N to bolt
   the joint. It may bend, and climb up to 6 m. Press N again to open it.
3. Only bolted joints carry oil. A joint opens by itself if a section is moved away.
- The pipe bridge crosses a road, 5.4 m high.
- Bridge pipes: bolt the guard rail of a bridge first (or the side arch of a 24 m span). Crane the
  bridge pipe down outside the rail and press N at each end. Then bolt pipe to pipe along the
  bridge, and at its ends down to the pipeline on the ground.
- Guests press N too, if the host lets them.
Conveyor sections still link by themselves.

LIGHTS (Signs and lights tab)
- Street light: set the bases up to 35 m apart, crane the lights on, bolt them. They wire to each
  other, so one wooden line pole within 40 m serves the row. 0.05 MW each.
- Light mast: from a wooden line pole within 40 m. 0.1 MW.
- Beside any light, \ turns all lights off or on.
The lamps glow, but they do not light up the ground: the game does not offer that to placed
pieces.

COAL: THE COAL PRESS (Coal station tab)
1. Set the coal press foundation within 30 m of a coal loader. Crane the press onto it, bolt it.
   It needs a wooden line pole, 1 MW. A covered gallery to the loader appears by itself.
2. Bring gravel: conveyor sections from a conveyor feed to the yellow mouth of the press. With a
   running jaw crusher within 20 m of the feed, rock and dirt become gravel on the way.
3. Bring crude oil or fuel: bolt a pipe to the brown pipe end.
A full box takes 8 m3 of gravel and 4 m3 of oil, and 75 seconds. The press keeps three boxes of
coal. Each loader within 30 m fills the coal box under it from there, in 90 seconds, for nothing.
To buy coal as before, set   buy_coal = yes   in the settings: $1,000 a box when no press feeds
the loader, and new boxes come full.

COAL BOXES
- Haul a full box, and crane it onto a fuel bay within 20 m of the feeder's hopper.
- A bay holds three. The station burns them one after another. A full box lasts 10 minutes at
  25 MW, longer at less. You see the coal go down in the box.
- To fill one, leave it on the truck and park under the loader's silo, or set it there.

SCENERY (Scenery tab)
Site cabin, open store container, gate house, barrier gate, fence, concrete barriers, cones,
signs, project board, flag, windsock, radio mast, path lights, parking, shelter, picnic table,
toilet, skip, fire point, workbench and four workers. And stores that go with what you build:
cable reels, insulators, pipes, oil drums, containers, gas bottles, beams, cement, tyres, crates.
They cost little and need no power. The barrier lifts when you come within 12 m; it never blocks
a truck.

POWER
  Coal station     25 MW, see above
  Wind turbine     up to 3 MW, changes with the wind
  Solar table      0.3 MW
  Hydro turbine    0.6 MW for each metre of drop, 10 MW at most. Its river intake stands within
                   80 m, the rack in the water. Water 0.8 m deep gives full power, less gives
                   less. The drop counts from the water's own level, so a dam that raises the
                   river raises the power
                   More than one: give an intake and its turbine the same number at their cards
  Generator        2 MW, used only when the plant needs it. Fuel $90 for 1 MW for 1 minute

MONEY
  Power sold       $80 for 1 MW for 1 minute
  Power bought     $100 for 1 MW for 1 minute, when the office's lines run short
  Running plant    jaw crusher 2 MW $260 a minute, screen deck 0.5 MW $90, winder 1.5 MW $240,
                   conveyor span 0.1 MW $20, pump station 0.3 MW $60
Nothing earns until its line reaches the grid office.

CONTRACTS
Eight clients: Builders, Roads and bridges, Grid company, Green energy, Town works, Mining
company, Power station, Oil company.
Each has one job open at a time, and the next opens when it is done. They pay by themselves,
once each, from $5,000 to $150,000. Work already standing counts.
Jobs you finished in an earlier version stay finished.

To use another contracting mod instead: contracts = no, in the settings.

SUPPLY ORDERS
Sell power, make steam power, or keep crushers, winders, pumps, conveyors or pumpjacks running, for a
number of minutes.
- An order's page shows once you have at least one of what it asks for.
- Press \ on its page to take it. One at a time. You have three times the minutes it needs.
- Time counts only while you deliver enough. Nothing is charged if you miss it.
- Each finished order makes the next of its kind bigger, up to size 6.
- An order under way is lost when you leave the site. Its size is kept.

SETTINGS (Mod Loader, "Grid and Contracts: code")
  next ]   back [   take \
  pay      100    income in percent: 50 for half, 200 for double. The host's setting counts
  fuels    duff 10, topsoil 4
  bolt     N      bolts pipe joints
  contracts yes   no: hides contracts and supply orders. Income goes on
  buy_coal no     yes: loaders buy coal, see THE COAL PRESS
  lights   on     the switch for all lights
  cables   yes    set to no if the cables look wrong or cost frames. Power still flows

MULTIPLAYER
The host's game runs everything and pays into the shared account. Guests see the same fuel levels,
oil, coal, contracts and pipe joints. Guests can bolt pieces and pipe joints with N if the host
lets them: see MULTIPLAYER in README_STEEL_KIT.txt, F6, Crew is the host's list. Only the host can take
orders, light or stop a power station, switch the lights and start the log processor.

REPORTING A PROBLEM
Send mods\modloader.log and say what you built. Lines from this mod start with stl_grid_code.

QUESTIONS, BUGS, IDEAS
Discord: https://discord.gg/mrkXR2KN9g
