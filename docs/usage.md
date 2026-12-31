# Usage

## starting it

    pcbmap <board.kicad_pcb | board.kicad_pro> [--mode heat|current|drop|xtalk]

Given a board (or its project file) it works out its settings from the board and shows every map it has inputs
for; the side panel says what to add for the ones that are missing. The inputs live in one file beside the
board, `BOARD.pcbmap.json`, which pcbmap writes for you; see [config.md](config.md).

`pcbmap-cli` takes the same argument and prints the results as text. More commands:

    pcbmap-cli info board.kicad_pcb      # what the reader found in the file
    pcbmap-cli config board.kicad_pcb    # everything that was worked out, as JSON
    pcbmap-cli guess board.kicad_pcb     # rough starting inputs
    pcbmap-cli pairs board.kicad_pcb ETH # every coupled signal pair, here those named like ETH
    pcbmap-cli import from.json board.kicad_pcb   # copy another board's inputs, or convert an old config

Started without an argument, the viewer reopens the board from last time.

The viewer prints one line per event to the terminal it was started from: what it is solving, how long each
stage took, the headline numbers, warnings, and when a watched file changes. `--quiet` turns that off.

## without saving

KiCad writes `_autosave-NAME.kicad_pcb` beside the board a few seconds after an edit (when its backup format
is set to zip archives and the location to the project folder, under Preferences > Common > Project Backup).
pcbmap watches for that file and reads it whenever it is newer than the board, so the maps follow edits
that are not saved yet; the status bar says when it is showing unsaved edits. Saving works as before and is
the fallback. Turn this off in pcbmap's Preferences if you only want saved boards.

Zone fills are whatever KiCad has in memory at that moment: new tracks and vias show at once, a pour only
changes after a refill (B).

## what a change did

The "Recent changes" list in the left panel shows, for every refresh, what was edited and what it did: vias, tracks, zone
fills and parts added or removed, copper cover per layer, the hottest point, which parts got warmer or cooler
and by how much, the spot on the board that moved most, and the supply current and drop. The same lines go to
the terminal. The list starts empty when a board is opened and is not kept between runs.

## menus

| menu | entries |
|---|---|
| File | Open, Open Recent, Reload, Import Inputs (from another pcbmap file), Export Image (the window as PNG), Export Report (the numbers as text), Export Settings as JSON, Quit |
| Edit | Part Inputs (watts, amps and supply per part, see [config.md](config.md)), Copy 3D Image (the picture alone, to the clipboard) |
| View | pick a map, flip, home, the six axis views, zoom |
| Preferences | the preferences dialog, and Colours to switch theme directly |
| Help | the controls list, about |

The icon bar under the menus follows KiCad's 3D viewer: open, reload, copy image, export image, zoom in / out /
starting view, turn about X, Y and Z in 10 degree steps, flip, move left / right / up / down, part inputs,
preferences.

## what is remembered

There is nothing to save: pcbmap never changes the board. Preferences (colours, grid cell size, ambient temperature,
cooling per face, wheel direction), the slider positions, the map last shown, the window size and the recent files are remembered
between runs, in `~/.config/pcbmap/pcbmap.conf` on Linux.
They are written as you change them, so stopping the app with ctrl+c in the terminal loses nothing.

Export Settings as JSON writes everything pcbmap worked out from the board and its inputs, to read or keep.

## working beside KiCad

pcbmap reads the saved board file, never KiCad's memory, and never writes to the board.

- Save in KiCad and the maps update on their own. The camera, the chosen map and all sliders stay put.
- The maps use the zone fills stored in the file. Press B in KiCad before saving if zones changed.
- Part fields travel with the board: change one in the schematic, update the PCB, save, and the maps follow.
  Editing `BOARD.pcbmap.json` by hand refreshes too.
- If a save breaks something a map needs (say the supply no longer reaches a load), that map is skipped with a
  note in the side panel and the others still update.
- F5 forces a reload.

## the maps

| map | what it shows |
|---|---|
| Heat | how much warmer than the surrounding air each layer runs |
| Current | amps squeezed through each millimetre of supply copper width; narrow necks glow |
| Voltage drop | voltage already lost on the way from the input to each point |
| Crosstalk | where a signal track runs close beside a fast neighbour |

All four buttons are always shown. A map without its inputs is greyed out, and hovering it says what it needs
(see [config.md](config.md)).

Move the mouse over a layer to read the value there and its position in board coordinates.

## controls

| input | action |
|---|---|
| left drag | turn the stack freely (trackball) |
| middle or right drag | move it |
| wheel | zoom |
| shift + wheel | move up / down |
| ctrl + wheel | move left / right |
| middle click, Space | turn around the point under the mouse |
| arrow keys | move in steps |
| + and - | zoom in steps |
| F | flip the board over |
| Z / shift Z | view from the top / bottom |
| Y / shift Y | view from the front / back edge |
| X / shift X | view from the right / left edge |
| R / shift R | turn the board counterclockwise / clockwise |
| Home | back to the starting view |
| 1 to 9 | pick a map |
| alt + wheel | spread the layers apart or together |
| alt + 1 to 9 | show or hide that layer |
| F5 | reload |

Mouse, wheel and view keys follow the defaults of KiCad's 3D viewer, including the animated flip and view
changes. Home differs on purpose: it returns to a tilted view, since a top-down one hides all layers but one. The bar across the top has the map buttons, sliders for how far the
layers are pulled apart, copper brightness and glow, and a checkbox per layer.

## what it looks like

Crosstalk: tracks glow where a fast signal runs close beside them.

![crosstalk map](images/crosstalk.png)

Current density in the supply copper.

![current density map](images/current.png)

After F: the board turned over, back copper on top.

![the board seen from the back](images/back.png)
