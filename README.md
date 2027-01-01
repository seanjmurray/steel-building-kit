# Steel Building Kit ADDON for CZ Site

**Build it piece by piece in Dirt Town, put it to work, and take it down again.** Set the footings, crane in every beam, bolt it down. Then run what you built: quarries, belts that load your trucks, a steelworks, oil, coal and a power grid. When you are done with it, cut it up and sell the steel. By **Taco's Mods**. Works in multiplayer.

[**Download on Nexus**](https://www.nexusmods.com/dirttown/mods/766) · [Releases](https://github.com/seanjmurray/steel-building-kit/releases) · [**How to build**](docs/README_STEEL_KIT.txt) · [Discord](https://discord.gg/mrkXR2KN9g)

![A truck crosses a 24 m truss bridge built from the kit](images/truss_bridge.jpg)

## New in 1.2.48

- **Implosion:** set charges on columns and beams, give each its delay, push the plunger. One to five stars for how much came down and how neatly
- **New demolition sounds** from real recordings: blasts, falling steel, the shear's jaws, and a long rumble when a whole part of a building goes
- **Hydro numbers:** you say which river intake feeds which turbine
- **Beam shear leans forward** on the coupler, so the jaws reach ahead
- **German and French**
- **Trucks are filled again** under bins, loadouts and stackers. On new installs since 1.2.35 a file was missing

Before that, in 1.2.44: wrecking ball and staging pad. In 1.2.37: beam shear and scrap magnet, sections lifted in one piece, ready-made plants, doors that open.

Everything else: [CHANGELOG](CHANGELOG.md)

## What you can build

| | |
|---|---|
| ![A crane sets the roof truss of a steel hall](images/steel_frame_and_crane.jpg)<br>**Steel buildings.** Columns, beams, floors, walls and roofs, up to any size. Each piece is craned in and bolted | ![A red steel frame with a roof and blue walls](images/steel_hall.jpg)<br>**Your own shape.** 8 m and 4 m bays, 45 degree corners, stairs, ramps to drive up, pitched roofs |
| ![Bolting a girder under a cable bridge](images/cable_bridge.jpg)<br>**Bridges.** Spans of 6, 12 and 24 m on piers you pour. Look at a piece, press N, and it is bolted | ![The outline of a planned building over white paint on the ground](images/site_plan.jpg)<br>**Site plans.** Pick a building, see every part it takes, have it marked on the ground, or have it built for you. Whole plants too |
| ![A crane carries two floors of bolted steel frame](images/two_floors_on_the_hook.jpg)<br>**Lift it in one piece.** Bolt a frame, a tower or a bridge span together on the ground, hook the crane to the green lights, set it down. It bolts itself on | ![The corner of a three-storey building comes down](images/corner_comes_down.jpg)<br>**Take it down again.** Cut posts and beams with the beam shear. The bolts groan, hold or let go. Collect the scrap with the magnet and sell it |

## What you can run

| | |
|---|---|
| ![A haul truck on the truck scale, its load on a digital board](images/haul_truck_on_the_scale.jpg)<br>**Loadout and scales.** Set the tonnes, stop under the bin, weigh out. For trucks up to 400 t | ![A conveyor bends away from the feed](images/conveyors.jpg)<br>**Quarry and belts.** Tips, conveyors, crushers, sorting, stackers and a sales silo |
| ![Boiler, stack and turbine of the coal station](images/coal_power_station.jpg)<br>**Power stations.** Coal, wind, sun and water. Sell what you do not use | ![A high voltage tower with its lines](images/high_voltage_line.jpg)<br>**A real grid.** Three classes of line, transformers and a grid office that pays you |
| ![A pipeline and an oil tank](images/oil_tank.jpg)<br>**Oil.** Survey the ground, drill, bolt the pipeline, refine, sell | ![A beam on the workshop's roller table](images/workshop.jpg)<br>**Make your own parts.** Your ore becomes steel, your steel becomes beams for the next building |

New here? Start a game on the map **Taco Valley 2**, press F6, page Site, and have the showcase built: 18 places with everything set up and running. There is a small version for slower computers. Then build your own: the steps are in [the kit's manual](docs/README_STEEL_KIT.txt).

Vehicles in the pictures are from the game or from other mods and are not included.

## Get it

Download the finished mod from its [Nexus page](https://www.nexusmods.com/dirttown/mods/766) or from this repository's [Releases](https://github.com/seanjmurray/steel-building-kit/releases). The green *Code* button does not give you the mod.

You need the [Dirt Town Mod Loader](https://www.nexusmods.com/dirttown/mods/87) and [CZ Site Build](https://www.nexusmods.com/dirttown/mods/550). CZ Concrete Works is optional, for poured foundations, floors and walls. For big sites you want **CZ Opti** from the CZ Enhanced Pack: Taco Valley with its 633 pieces ran at more than 60 frames a second with it, and at 11 on another computer without it.

### Install or update

1. Install the Mod Loader and CZ Site Build first
2. Close the game and extract the zip
3. Drag the folder `mods` from the zip onto your Dirt Town folder and let Windows merge it. In Steam: right-click Dirt Town > Manage > Browse local files

That is all. Start the game, press **P** on foot for the pieces and **F6** for the menu. Saves and settings stay when you update. In multiplayer, every player installs all of it, in the same versions: the Mod Loader, CZ's mods and the kit. Who has only the pieces sees no bolts and cannot bolt or cut.

### Manuals

[The kit](docs/README_STEEL_KIT.txt), [the grid and machines](docs/README_GRID.txt), [the showcase map](docs/README_TACO_VALLEY.txt). What changed: [CHANGELOG](CHANGELOG.md).

Questions, bugs, ideas or pictures of your site: join the [Discord](https://discord.gg/mrkXR2KN9g).

## Is my copy the real one?

Compare the SHA-256 of your zip with the one listed here: [VERIFY](VERIFY.md).

## Make something for it

The kit is open to other mods. **[Start here: the modding guide](modders/README.md)**

- **No code:** one text file adds your own bolted pieces, machines, generators and sounds. They get the bolting, the glow, the cables, multiplayer and saving from the kit
- **Luau:** switch your machine up and down, ask if a piece is bolted, play sounds
- **With a DLL:** one header gives you parts lists for whole buildings, a check of what stands, machines, totals and events

There is a [working example](modders/steel_addon_example) to copy and a [checker](modders/check_addon.py) that finds mistakes before you start the game. Everything in [`modders`](modders) is free to use and ship in your own mods.

## What is in here

| Folder | Holds |
|---|---|
| `modders` | for modders: [guide](modders/README.md), example, checker, piece list and header |
| `docs` | the manuals that come with the mod, and [how a release is made](docs/RELEASING.md) |
| `checksums` | the fingerprint of every release |

The source is not public. A modder or a tester who wants to check something can ask on the Discord.

## License

Copyright (c) 2026-2027 Taco's Mods. All rights reserved, for every version. The full text: [LICENSE](LICENSE.txt). In short:

- **Yes:** play it, film it and earn with your videos, share your saves and layouts, and make mods that need the kit or work with it
- **No, not without asking:** upload it or parts of it elsewhere, changed or not, or use its code, models, sounds or texts in something else
- The folder `modders` is the exception: take what you need from it for your own mods

Want to use something, or saw a copy? Tell us on the [Discord](https://discord.gg/mrkXR2KN9g).

## Thanks

- **CZ** for CZ Site Build and CZ Concrete Works, which this kit stands on
- **Unselfishcolt** for [Dirt Town Contractor](https://www.nexusmods.com/dirttown/mods/768), with a contract that builds a shop from this kit
- The author of the Dirt Town Mod Loader

This mod was made with the help of AI.
