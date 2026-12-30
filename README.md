# pcbmap

Shows the copper layers of a KiCad board as a 3D stack with physical maps lit up on the copper: heat, supply
current, voltage drop and crosstalk. It runs beside KiCad and refreshes each time the board is saved.

![heat map on the layer stack](docs/images/heat.png)

## how it works

1. Reads the `.kicad_pcb` directly (tracks, vias, pads, filled zones, stack-up). KiCad is not needed to run it.
   What the layout cannot say (part power, supply loads) is typed into a small table and kept in
   `BOARD.pcbmap.json` beside the board.
2. Draws the copper of every layer into a 0.5 mm grid.
3. Solves steady-state heat and DC current on that grid, and scores how closely signal tracks run together.
4. Renders one sheet per layer with OpenGL and colours the maps in a shader.
5. Watches the board file; a save triggers a new solve (about a second on a 220 x 110 mm board).

Details: [usage](docs/usage.md), [inputs](docs/config.md), [all parameters](docs/parameters.md),
[the model and its limits](docs/model.md), [the maths](docs/math.md).

## build

Needs a C++20 compiler, CMake, Qt 6 (Widgets, OpenGLWidgets), Eigen 3 and nlohmann_json.

    sudo apt install cmake ninja-build g++ libeigen3-dev nlohmann-json3-dev qt6-base-dev libgl1-mesa-dev
    cmake -B build -G Ninja
    cmake --build build
    ctest --test-dir build

`-DPCBMAP_APP=OFF` builds only the library and the command-line tool (no Qt).
`cmake --build build --target docs` builds the API reference with Doxygen.

## run

    ./build/pcbmap board.kicad_pcb        # the viewer (.kicad_pro works too)
    ./build/pcbmap-cli board.kicad_pcb    # the numbers, no window

Crosstalk shows up on any board. Heat and supply maps need a few numbers the layout does not hold (watts per
part, the supply voltage, amps per load): type them in under Edit > Part Inputs
([what to enter, with examples](docs/config.md)).

Leave it open next to KiCad. Refill zones (B) and save in KiCad to refresh the maps.

The view moves like KiCad's 3D viewer: drag to turn, middle or right drag to move, wheel to zoom (shift and
ctrl + wheel move up/down and left/right), F to flip the board over, Z / Y / X for the axis views, 1 to 9 to
pick a map. Full list in [usage](docs/usage.md).

| current density | crosstalk | flipped (F) |
|---|---|---|
| ![current](docs/images/current.png) | ![crosstalk](docs/images/crosstalk.png) | ![back](docs/images/back.png) |
