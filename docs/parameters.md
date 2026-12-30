# Parameters

Everything that shapes the maps, in one place. Most of it is worked out from the board; the first table is
the only part you have to supply.

## what you enter

Per part, in Edit > Part Inputs, as fields in KiCad, or in a JSON config. Details and examples:
[config.md](config.md).

| parameter | where | example | feeds | what happens without it |
|---|---|---|---|---|
| Heat (W), `Power_W` | every part that gets warm | `1.5` | heat | no heat map |
| Supply in (V), `Supply_V` | the one part the supply enters through | `12`, `9-24` | current, voltage drop | no supply maps |
| Draws (A), `Load_A` | parts fed straight from that supply | `0.6`, `7.2W` | current, voltage drop | no supply maps |
| Series (ohm), `Ohm` | fuses, pass transistors | `0.012` | current, voltage drop | the supply map stops at that part |

## what you can adjust

| parameter | where | default | effect |
|---|---|---|---|
| ambient temperature | Preferences | 25 C | shifts every absolute temperature; the rise stays the same |
| cooling per face | Preferences | 11 W/m2K (still air) | higher means cooler: about 25 to 50 with a fan |
| grid cell | Preferences | 0.5 mm | finer resolves narrow copper better and solves slower |
| supply voltage | slider in the bar, when the supply is a range | low end | loads given in watts draw more current at lower voltage |
| show unsaved edits | Preferences | on | follow KiCad's autosave file between saves |
| spread, copper, glow, layers | the bar above the view | | how the picture is drawn; no effect on the numbers |

## what comes from the board

| parameter | taken from | used by |
|---|---|---|
| copper shapes | tracks, arcs, vias, pads and filled zones of each layer | everything |
| copper thickness per layer | the board's stack-up (35 um if not given) | heat, supply |
| dielectric between layers | the board's stack-up | heat (layer to layer), crosstalk (track height) |
| vias and plated holes | their drill size, with a 20 um copper wall | heat and supply current between layers |
| board outline | Edge.Cuts | where the board ends |
| supply nets | followed from the supply input through fuses, shunts and parts with a series resistance | supply |
| shunt resistance | a resistor's value, when it is 1 ohm or less and sits in the supply path | supply |
| which nets are signals | every net not named like ground or a supply rail | crosstalk |
| how fast a signal is | its name: reset, enable, LED and address lines are static, I2C / UART / CAN slow, the rest fast | crosstalk |
| differential pairs | nets ending in `_P` / `_N` | crosstalk (a pair is not its own neighbour) |

## fixed in the model

| constant | value |
|---|---|
| copper thermal conductivity | 390 W/mK |
| laminate thermal conductivity | 0.8 W/mK in plane, 0.3 W/mK through |
| copper resistivity | 1.72e-8 ohm m |
| crosstalk reach | neighbours within 1.5 mm |

## only in a JSON config

For when the derived values need overriding; the keys are listed in [config.md](config.md).

| parameter | key |
|---|---|
| a different stack than the board declares | `stack` |
| different cooling on the top and bottom face | `air.h_top`, `air.h_bottom` |
| via wall thickness | `plating_um` |
| supply on one layer only | `dc.layer` |
| only certain pads of the source or a load | `dc.source.pads`, `dc.loads[].pads` |
| which nets are skipped, and the speed of each | `crosstalk.skip`, `crosstalk.speed` |
