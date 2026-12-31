# Make something for the Steel Building Kit

Add your own bolted pieces, machines and power stations, or let your mod read and use what players build. Everything in this folder is free to use, change and ship in your own mods.

| You want to | You need | Start with |
|---|---|---|
| Add pieces that bolt on, machines, generators, sounds | One text file, no code | [ADDON_GUIDE.txt](ADDON_GUIDE.txt) and [the example](steel_addon_example) |
| Control your machine from a script | Luau | [Scripts](#scripts), below |
| Pay for finished buildings, react to loaded trucks, read the grid | A mod with a DLL | [README_FOR_MODDERS.txt](README_FOR_MODDERS.txt) and [steel_kit_api.h](steel_kit_api.h) |

Get the folder as one zip, `Steel_Kit_for_modders.zip`, from the [1.2.21 release](https://github.com/seanjmurray/steel-building-kit/releases/tag/v1.2.21). To test, you need the [kit itself](https://www.nexusmods.com/dirttown/mods/766) 1.2.21 or newer, the [Mod Loader](https://www.nexusmods.com/dirttown/mods/87) and [CZ Site Build](https://www.nexusmods.com/dirttown/mods/550).

## Your first add-on

1. Copy `steel_addon_example` into `Dirt Town\mods` and start the game. Build it from the tab *Compressor station*.
2. Close the game. Copy the folder under a new name and give every piece an id of your own. Don't start ids with `stl_`, and never rename them once released.
3. Change it piece by piece. The pieces themselves (`.toml`, `.mesh`, `.jpg`) are made like those of any CZ Site Build pack.
4. Check it before you start the game. This needs Python 3.11:
   ```
   python check_addon.py "C:\path\to\Dirt Town\mods\your_mod"
   ```
5. In the game, look for `add-on` in `mods\modloader.log`. It says what was read and what is wrong.

## What the text file looks like

`steel_addon.toml` says where a piece goes, where its bolts are and what it does. This is a compressor that bolts onto the kit's machine foundation and runs on the grid:

```toml
kit  = 1
name = "Compressor station"

[[piece]]
id    = "exa_comp"
title = "Air compressor"
kg    = 1900
ends  = [[-1.0, 0, 0], [1.0, 0, 0]]          # two ends, bolted one at a time
box   = [[-1.1, 0, -0.7], [1.1, 1.8, 0.7]]   # its size: low corner, high corner

[[place]]
piece = "exa_comp"
on    = "stl_pad"                            # the kit's machine foundation
at    = [0, 0.3, 0]

[[machine]]
id    = "exa_comp"
title = "Air compressor"
uses  = 0.4                                  # MW. A generator has makes instead
pay   = 60                                   # $ a minute while it runs
cable = [-0.4, 1.75, 0]                      # where its cable ends
sound = "./compressor"                       # sounds\compressor.wav in your mod
```

Lengths are in metres and y is up. From this file your piece gets the glow, the card, the wrench, the three levels of difficulty, tag lines, its cable, multiplayer and saving.

Good pieces to build on: `stl_pad` (any machine), `stl_m_plate` and `stl_m_col` (the 8 m frame), `stl_m_deck` (a floor). All pieces, with size, weight and price, are in [kit_pieces.csv](kit_pieces.csv).

## Scripts

Call these from the Luau script of your piece. `name` is the name of the placed piece, as CZ Site Build gives it.

```lua
if stl_grid then                                    -- nil without Grid and Contracts
    if stl_grid.bolted(name) == 1 then              -- every bolt is in
        stl_grid.run(name, 0.5, 2)                  -- works at half its power for 2 seconds. Call it again before they are over
    end
    local steel = stl_grid.count("steel")           -- tonnes of steel made on this site
end
```

`stl_grid.running`, `stl_grid.sound` and `stl_grid.loop` are in the [guide](ADDON_GUIDE.txt).

## Mods with a DLL

Copy `steel_kit_api.h` into your project. It needs only `windows.h` and links to nothing. Without the kit it answers "not there", so your mod still loads.

```cpp
#include "steel_kit_api.h"
static SteelKit kit;

// call once a second from the game's tick, on the host or in solo play
void watch() {
    static bool begun = false; static unsigned seen = 0; static double tonnes = 0;
    if (!kit.grid()) return;                               // the kit is missing or older than 1.2
    STLEventV1 e;
    if (!begun) { begun = true; kit.Event(~0u, &e); seen = e.number; }   // skip what happened before
    while (kit.Event(seen, &e)) {
        seen = e.number;
        if (!strcmp(e.kind, "truck_loaded") && !strcmp(e.what, "gravel")) tonnes += e.amount;
    }
}
```

| Ask for | With |
|---|---|
| Any building, hall or bridge as a parts list with places, prices and weights | `Plan`, `PlanPiece`, `PlanStep` |
| How much of it stands, piece by piece | `PlanCheck` |
| Bolted ends of a piece, and every way pieces go together | `Ends`, `Place` |
| Machines, what they lack, totals of the site | `Machine`, `Count` |
| What just happened: truck loaded, part made, plan finished | `Event` |
| Hide the kit's contracts while yours run | `HoldContracts` |
| Drive your add-on's machines, play sounds | `Run`, `Sound`, `Loop` |

Worked examples, with a contract that pays for a finished building, are in [README_FOR_MODDERS.txt](README_FOR_MODDERS.txt). For a mod that already does this, see [Dirt Town Contractor](https://www.nexusmods.com/dirttown/mods/768) by Unselfishcolt.

## What stays the same

- `kit = 1` files keep working with every later release
- A function with `V1` in its name never changes. If one has to differ, a `V2` appears beside it
- Released piece ids (`stl_...`) are never renamed or removed

## Please

- Don't ship the kit's own files. Ask players to install it, and link to its [page](https://www.nexusmods.com/dirttown/mods/766)
- Say in your description that everyone in a multiplayer game needs the same add-ons in the same version
- Use only sounds and models you made or have the rights to

Something missing, or something doesn't work? [Open an issue](https://github.com/seanjmurray/steel-building-kit/issues) or ask on the [Discord](https://discord.gg/mrkXR2KN9g). For a bug, add your `steel_addon.toml` and `modloader.log`.
