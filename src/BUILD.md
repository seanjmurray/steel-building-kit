# Building the two DLLs

`tim.cpp` is the kit (bolting, forms, tag lines). `grid.cpp` with `panel.cpp` is Grid and Contracts (power, machines, sound, plans, menu).

You need MinGW-w64 (g++, 64 bit) and three things that are not in this repository:

- `modloader.h` from the SDK of the Dirt Town Mod Loader
- `site_build_api.h` from CZ Site Build
- Dear ImGui 1.92.9 (docking), as it comes with the Mod Loader's source, with its `imconfig_game.h`

```
X="x86_64-w64-mingw32-g++ -shared -static -O2 -s -frandom-seed=stl -I$SDK -I$CZ_SITE_BUILD"
C="x86_64-w64-mingw32-g++ -O2 -w -frandom-seed=stl -I$SDK -I$IMGUI -DIMGUI_USER_CONFIG=\"imconfig_game.h\""
for f in imgui imgui_draw imgui_widgets imgui_tables; do $C -c $IMGUI/$f.cpp -o $f.o; done
$C -c panel.cpp -o panel.o
for n in steel grid; do x86_64-w64-mingw32-windres stl_${n}_code.rc -O coff -o $n.res; done
L="-Wl,--subsystem,windows -Wl,--no-insert-timestamp"
$X tim.cpp steel.res $L -Wl,--image-base,0x2d0000000 -o stl_steel_code.dll
$X grid.cpp imgui.o imgui_draw.o imgui_tables.o imgui_widgets.o panel.o grid.res $L -Wl,--image-base,0x2e0000000 -o stl_grid_code.dll
```

Some headers (`spots.h`, `joints.h`, `tags.h`, `grid_slots.h` and others) are tables written by the scripts that make the models.

`rigid.h` has no game in it: it moves bolted parts as one body, and can be tested with [Jolt](https://github.com/jrouwe/JoltPhysics) alone.
