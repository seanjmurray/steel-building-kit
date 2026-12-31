# Steel Building Kit ADDON for CZ Site

A mod for **Dirt Town** by **Taco's Mods**. Set the footings, crane every piece into place, bolt it on. Then run the site: quarries, belts that load your trucks, a steelworks, oil, coal, and a power grid. Works in multiplayer. Grid and Contracts, the part with the power and the machines, is included.

![A haul truck on the large scale](images/haul_truck_on_the_scale.jpg)

## Get it

Download the finished mod from its [Nexus page](https://www.nexusmods.com/dirttown/mods/766) or from this repository's [Releases](https://github.com/seanjmurray/steel-building-kit/releases). The green *Code* button gives you the source, not the mod.

You need the [Dirt Town Mod Loader](https://www.nexusmods.com/dirttown/mods/87) and [CZ Site Build](https://www.nexusmods.com/dirttown/mods/550). CZ Concrete Works is optional, for poured foundations, floors and walls.

### Install or update

1. Install the Mod Loader and CZ Site Build first
2. Close the game and extract the zip
3. Drag the folder `mods` from the zip onto your Dirt Town folder and let Windows merge it. In Steam: right-click Dirt Town > Manage > Browse local files

That is all. Start the game, press **P** on foot for the pieces and **F6** for the menu. Saves and settings stay when you update.

*Optional:* `OPTIONAL_installer.bat` in the zip does step 3 for you. You do not need it.

### Manuals

[The kit](docs/README_STEEL_KIT.txt), [the grid and machines](docs/README_GRID.txt), [the showcase map](docs/README_TACO_VALLEY.txt). What changed: [CHANGELOG](CHANGELOG.md).

Questions, bugs, ideas or pictures of your site: join the [Discord](https://discord.gg/mrkXR2KN9g).

## Pictures

| | |
|---|---|
| ![Cable bridge](images/cable_bridge.jpg) Look at a piece and bolt it | ![Floor form](images/poured_floor.jpg) Pour your own floors |
| ![Showcase map](images/showcase_from_above.jpg) An earlier showcase site | ![Ramps and roofs](images/ramps_and_roofs_preview.png) Ramps and sloped roofs |

Vehicles in the pictures are from the game or from other mods and are not included.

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
| `src` | the C++ and Luau source of both DLLs. See [BUILD](src/BUILD.md) |
| `modders` | for modders: [guide](modders/README.md), example, checker, piece list and header |
| `docs` | the manuals that come with the mod, and [how a release is made](docs/RELEASING.md) |
| `checksums` | the fingerprint of every release |

Models and sounds are in the download, not in the source.

## Thanks

- **CZ** for CZ Site Build and CZ Concrete Works, which this kit stands on
- **Unselfishcolt** for [Dirt Town Contractor](https://www.nexusmods.com/dirttown/mods/768), with a contract that builds a shop from this kit
- The author of the Dirt Town Mod Loader

This mod was made with the help of AI.
