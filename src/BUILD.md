# Building the two DLLs

`tim.cpp` is the kit (bolting, forms, tag lines). `grid.cpp` with `panel.cpp` is Grid and Contracts (power, machines, sound, plans, menu).

You need MinGW-w64 (g++, 64 bit) and three things that are not in this repository:

- `modloader.h` from the SDK of the Dirt Town Mod Loader
- `site_build_api.h` from CZ Site Build
- Dear ImGui 1.92.9 (docking), as it comes with the Mod Loader's source, with its `imconfig_game.h`

```
X="x86_64-w64-mingw32-g++ -shared -static -O2 -s -I$SDK -I$CZ_SITE_BUILD"
C="x86_64-w64-mingw32-g++ -O2 -w -I$SDK -I$IMGUI -DIMGUI_USER_CONFIG=\"imconfig_game.h\""
for f in imgui imgui_draw imgui_widgets imgui_tables; do $C -c $IMGUI/$f.cpp -o $f.o; done
$C -c panel.cpp -o panel.o
$X tim.cpp -o stl_steel_code.dll
$X grid.cpp panel.o imgui*.o -o stl_grid_code.dll
```

Some headers (`spots.h`, `joints.h`, `tags.h`, `grid_slots.h` and others) are tables written by the scripts that make the models.
