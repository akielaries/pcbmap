# Inputs

pcbmap takes the board file and works out as much as it can from it. A few numbers are not in a layout at
all: how many watts a part burns, how many amps it draws. Those you type in, either in pcbmap's own
table or as fields on the parts in KiCad.

## what comes from the board

| setting | where it comes from |
|---|---|
| layer stack | the board's stack-up (copper and dielectric thicknesses) |
| crosstalk: which nets are signals | everything except ground and supply rails, recognised by name (GND, +5V, VBUS, 3V3, ...) |
| crosstalk: track height | the thinnest dielectric in the stack |
| crosstalk: how fast a net is | guessed from the name: reset, enable, LED and address lines are static, I2C / UART / CAN are slow, the rest fast |
| supply nets, fuses and shunts | followed outward from the supply input through two-pad parts with a known resistance |
| supply copper | the supply nets on every layer, joined by their vias and plated holes |

## the numbers you supply

Four numbers per part, at most. Most parts need none.

| column in pcbmap | field in KiCad | put it on | meaning | needed for |
|---|---|---|---|---|
| Heat (W) | `Power_W` | parts that get warm | heat the part makes, in watts | heat map |
| Supply in (V) | `Supply_V` | the one connector or part the supply enters through | supply voltage or a range (`12`, `9-24`); marks the source | current and voltage drop maps |
| Draws (A) | `Load_A` | parts that take current from that supply | current drawn in amps, or power as `7.2W` | current and voltage drop maps |
| Series (ohm) | `Ohm` | fuses and other series parts in the supply path | their resistance | following the supply past that part |

Values may carry a prefix or unit: `0.35`, `350m`, `12 V`, `0R012`.

Resistors under 1 ohm that sit between two supply nets are taken as shunts from their value, so they need no
series resistance. A fuse has no resistance in its value, so it needs one; without it the supply map stops at
the fuse and says so. What fuses and shunts burn is added to the heat map.

Cooling uses 25 C ambient and still air (11 W/m2K per face); change both in Preferences.

### a supply that varies

If the input may be anything in a range, write the range as the supply voltage: `9-24`. A slider for the
input voltage then appears in the bar above the view, and the supply and heat maps are solved at the voltage
it is set to. It starts at the low end, which is the worst case.

For this to mean anything, give the loads that sit behind their own regulator in watts instead of amps:
`7.2W`. Such a load takes the same power at any input voltage, so it draws more current as the voltage drops
(7.2 W is 0.3 A at 24 V and 0.8 A at 9 V). A load written in amps stays fixed. Rails made on the board
(5 V, 3.3 V) do not move with the input and need nothing special.

On the backplane example below, with the range 9-24 and the slots in watts (18 W for slot 0, 7.2 W for the
others, 3 W and 1.44 W for the two modules):

| input | current | worst drop | lost in copper | hottest point |
|---|---|---|---|---|
| 9 V | 6.49 A | 260 mV | 0.98 W | +30.9 C |
| 12 V | 4.87 A | 195 mV | 0.55 W | +19.8 C |
| 24 V | 2.44 A | 97 mV | 0.14 W | +18.1 C |

### typing them into pcbmap

Edit > Part Inputs (Ctrl+I, or the table icon in the toolbar) lists the board's parts. Type into a cell and
press Enter; the maps update about a second later. Clear a cell to remove the value.

![the part inputs table](images/inputs.png)

Chips, connectors, fuses and inductors are listed; tick "show every part" for the rest, or type in the search
box. Values are kept in `BOARD.pcbmap.json` beside the board, written by pcbmap. Grey values come from
fields in the schematic; typing over one overrides it.

### guessing

"Guess the rest" in the table fills every empty cell from rules of thumb, for when you want maps now and
numbers later. Values you typed stay as they are. `pcbmap-cli guess board.kicad_pcb` prints the same.

| guessed | from |
|---|---|
| supply input and voltage | a small connector on a net or with a value named like an input (VIN, JACK, "12V IN"); 12 V if no name gives a voltage |
| fuse resistance | the current rating in its value, about 0.15 / amps squared |
| chip heat | package size: 1 W for 200 pads and up, 0.4 W from 64, 0.15 W from 20, else 0.05 W |
| loads | 0.5 A for each connector and 0.1 A for each chip that sits on the supply; current monitors are skipped |

These are starting points and can be off by several times. They show where copper is thin and which areas
run warm relative to others; replace the ones that matter with real numbers.

### what counts as a load

Only parts whose pads sit on the supply nets themselves: the slots, and the regulators that are fed from the
supply. A chip on a 3.3 V rail made on the board is not a load of its own; what it draws is part of what its
regulator takes from the supply. How that regulator behaves decides the rest:

- behind a switching regulator the power is constant, so the supply current falls as the input voltage rises.
  Give the regulator's draw in watts (`1.44W`).
- behind a linear regulator the current is the same at any input voltage, and the extra volts turn into heat
  in the regulator. Give it in amps (`0.12`).

### or as fields in KiCad

Add the fields from the table above to the symbols in the schematic, then update the PCB from the schematic.
Names are not case sensitive. This keeps the numbers with the design instead of beside it.

### where the numbers come from

| part | a fair estimate |
|---|---|
| chip | supply voltage x typical supply current from the datasheet |
| linear regulator | (volts in - volts out) x current out |
| switching regulator | power out x (1 / efficiency - 1); 5 V at 1 A and 90 percent is about 0.55 W |
| fuse | resistance from the datasheet; resettable fuses are typically 10 to 50 milliohm |
| load | what the part or slot takes from the input supply at its busiest |

Rough numbers are fine. The maps are for finding hot spots and thin copper, and they refresh as soon as a
number changes, so start with guesses and tighten the ones that matter.

## example: a backplane

A 4-layer backplane: 12 V comes in on a barrel jack, passes a fuse, and is handed to six slots through 10
milliohm shunts. Two small modules make 5 V and 3.3 V, and an Ethernet switch is the warmest chip.

| part | what it is | Heat (W) | Draws (A) | Supply in (V) | Series (ohm) |
|---|---|---|---|---|---|
| J1 | 12 V input jack | | | 12 | |
| F1 | 5 A fuse | | | | 0.012 |
| J4 | slot 0, the compute card | | 1.5 | | |
| J5 to J9 | slots 1 to 5 | | 0.6 each | | |
| U1 | 5 V module | 0.35 | 0.25 | | |
| U9 | 3.3 V module | 0.2 | 0.12 | | |
| U10 | Ethernet switch | 1.0 | | | |
| U2 | | 0.17 | | | |
| U11 | | 0.1 | | | |

The shunts R10 to R15 are picked up from their values. Result: 4.87 A from the jack, 195 mV worst drop,
0.55 W lost in copper, 2.70 W of heat in total and a hottest point 19.8 C above ambient, at the fuse.

## example: a compute board

An 8-layer FPGA and microcontroller board. The difference from the backplane is where the heat comes from:
many chips and a chain of regulators. The supply path is short, and crosses three layers.

| part | what it is | Heat (W) | how it was estimated |
|---|---|---|---|
| U100 | Artix-7 FPGA | 1.5 | vendor power estimator, moderate design |
| U11 | STM32H7 | 0.5 | 3.3 V x 150 mA |
| U17 | Ethernet switch | 0.5 | 3.3 V x 150 mA |
| U21 | DDR3L memory | 0.3 | 1.35 V x 220 mA |
| U13 | USB PHY | 0.2 | |
| J18, J19 | SFP cages | 1.0 each | a module's rated power |
| U2, U3 | 12 V buck converters | 0.4 each | about 4 W out at 90 percent |
| U5, U6 | 5 V buck converters | 0.25, 0.2 | |
| U9 | 1.8 V to 1.0 V linear regulator | 0.25 | 0.8 V x 300 mA |
| U10 | 1.8 V to 1.2 V linear regulator | 0.12 | 0.6 V x 200 mA |

Result: 6.62 W in total, hottest point 38.4 C above ambient at the small linear regulator U9, which has the
least copper to spread into. These are illustrative numbers, not measurements.

For the supply maps, 12 V comes in on the barrel jack and passes a fuse, a reverse-protection transistor
and a 10 milliohm sense resistor before it reaches the two buck converters:

| part | what it is | Draws | Supply in (V) | Series (ohm) |
|---|---|---|---|---|
| J1 | 12 V barrel jack | | 12 | |
| F1 | 3 A resettable fuse | | | 0.05 |
| Q1 | reverse-protection transistor | | | 0.013 (its on resistance) |
| U2 | 12 V to 5 V buck | 4.5W | | |
| U3 | 12 V to 3.3 V buck | 3W | | |

The sense resistor R2 is picked up from its value. Result: 0.62 A from the jack, 181 mV worst drop, of which
about 130 mV is in copper: this path runs through tracks as narrow as 0.15 to 0.25 mm on three layers.

Only the 12 V tree is mapped. The rails the converters make (5 V, 3.3 V, 1.8 V and so on) are separate
supplies; what their parts draw shows up as the converters' load.

## optional: a JSON config

To override what pcbmap works out (the stack, which nets count as signals, the supply path), pass a JSON
file instead of the board. `pcbmap-cli config board.kicad_pcb > board.json` writes one with everything pcbmap worked out,
ready to edit. `configs/backplane.json` is a hand-written example.

```json
{
  "name": "Backplane",
  "board": "../boards/backplane.kicad_pcb",
  "cell_mm": 0.5,
  "plating_um": 20,
  "stack": {
    "F.Cu":   { "cu_um": 35, "slab_mm": 0.24, "below_mm": 0.48 },
    "In1.Cu": { "cu_um": 35, "slab_mm": 0.48, "below_mm": 0.48 },
    "In2.Cu": { "cu_um": 35, "slab_mm": 0.48, "below_mm": 0.48 },
    "B.Cu":   { "cu_um": 35, "slab_mm": 0.24, "below_mm": 0.0 }
  },
  "air": { "ambient_c": 25, "h_top": 11, "h_bottom": 11 },
  "parts": { "U10": 1.0, "U1": 0.35 },
  "dc_heat_parts": ["F1", "R10"],
  "dc": {
    "layer": "F.Cu",
    "volt": 12.0,
    "nets": ["/POWER/VIN_RAW", "VBUS", "S0_VBUS"],
    "source": { "ref": "J1" },
    "bridges": [ { "ref": "F1", "a": "/POWER/VIN_RAW", "b": "VBUS", "ohm": 0.012 } ],
    "loads": [ { "ref": "J4", "name": "slot 0", "amp": 1.5 } ]
  },
  "crosstalk": {
    "skip": "(^GND$|VBUS|^\\+|^$)",
    "height_mm": 0.48,
    "reach_mm": 1.5,
    "speed": [ ["RESET|LED", 0.0], ["SDA|SCL|UART", 0.25], ["ETH|CLK|SCK", 1.0] ]
  }
}
```

| key | meaning |
|---|---|
| `board` | path to the `.kicad_pcb`, relative to the config file |
| `cell_mm` | grid cell size; 0.5 is a good default |
| `plating_um` | copper wall thickness of vias and plated holes |
| `stack` | per copper layer, front to back: copper thickness, the laminate that spreads heat with it (`slab_mm`), and the dielectric down to the next layer (`below_mm`). Left out: derived from the board's stack-up |
| `air` | ambient temperature and one cooling coefficient per face in W/m2K; 11 is still air |
| `parts` | watts dissipated per part reference; drives the heat map |
| `dc` | the supply path; drives the current and voltage drop maps. `layer` limits it to one copper layer, leave it out to use all of them |
| `dc.nets` | every net the supply current flows through |
| `dc.source` | the part the supply enters through; its pads on the supply nets are held at `volt` |
| `dc.bridges` | two-pad parts in the path (fuse, shunt) as a resistance between net `a` and net `b` |
| `dc.loads` | parts that draw current. `pads` (a list of pad numbers) narrows it to certain pads |
| `dc_heat_parts` | bridges whose own loss is added to the heat map |
| `crosstalk.skip` | regular expression for nets that are not signals (ground, supplies) |
| `crosstalk.height_mm` | height of the tracks above their reference plane |
| `crosstalk.reach_mm` | how far to look for a neighbour |
| `crosstalk.speed` | `[pattern, factor]` pairs, first match wins: 1 for fast nets, 0 for static ones. Unlisted nets count as fast |

