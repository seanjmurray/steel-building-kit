# Steel Building Kit + Grid and Contracts

A mod for **Dirt Town** by **Taco's Mods**. Set the footings, crane every piece into place, bolt it on. Then run the site: quarries, belts that load your trucks, a steelworks, oil, coal, and a power grid. Works in multiplayer.

![A haul truck on the large scale](images/haul_truck_on_the_scale.jpg)

## Get it

Download the finished mod from its [Nexus page](https://www.nexusmods.com/dirttown/mods/766) or from this repository's [Releases](https://github.com/seanjmurray/steel-building-kit/releases). The green *Code* button gives you the source, not the mod.

You need the [Dirt Town Mod Loader](https://www.nexusmods.com/dirttown/mods/87) and [CZ Site Build](https://www.nexusmods.com/dirttown/mods/550). CZ Concrete Works is optional, for poured foundations, floors and walls.

Install steps and the manual: [the kit](docs/README_STEEL_KIT.txt), [the grid and machines](docs/README_GRID.txt). What changed: [CHANGELOG](CHANGELOG.md).

## Pictures

| | |
|---|---|
| ![Cable bridge](images/cable_bridge.jpg) Look at a piece and bolt it | ![Floor form](images/poured_floor.jpg) Pour your own floors |
| ![Showcase map](images/showcase_from_above.jpg) The optional showcase map | ![Ramps and roofs](images/ramps_and_roofs_preview.png) Ramps and sloped roofs |

Vehicles in the pictures are from the game or from other mods and are not included.

## Is my copy the real one?

Compare the SHA-256 of your zip with the one listed here: [VERIFY](VERIFY.md).

## Make something for it

[`modders/`](modders) has everything, free to use and ship in your own mods:

- **No code:** add bolted pieces, machines, generators and sounds with one text file. Start with [ADDON_GUIDE.txt](modders/ADDON_GUIDE.txt) and copy the working example
- **With a DLL:** [steel_kit_api.h](modders/steel_kit_api.h) gives you plans, part lists, bolted ends, machines, totals and events

## What is in here

| Folder | Holds |
|---|---|
| `src` | the C++ and Luau source of both DLLs. See [BUILD](src/BUILD.md) |
| `modders` | guide, example, checker, piece list and header |
| `docs` | the manuals that come with the mod |
| `checksums` | the fingerprint of every release |

Models and sounds are in the download, not in the source.

## Thanks

- **CZ** for CZ Site Build and CZ Concrete Works, which this kit stands on
- **Unselfishcolt** for [Dirt Town Contractor](https://www.nexusmods.com/dirttown/mods/768), with a contract that builds a shop from this kit
- The author of the Dirt Town Mod Loader

This mod was made with the help of AI.
