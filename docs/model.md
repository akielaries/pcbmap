# The model and its limits

pcbmap is for finding hot spots, starved copper and risky track runs while laying out a board, and for
comparing layout options. It is not a sign-off tool.

## grid

The board is cut into square cells (0.5 mm by default), one node per cell and copper layer. Copper is drawn at
a finer resolution and each cell keeps the share of its area that is copper, so thin tracks count for what they
are worth. Pads are drawn in their real shape (round, rectangle, rounded rectangle, oval, custom) and arc
tracks as arcs.

## heat

- In each layer heat spreads sideways through the copper and its share of laminate.
- Between layers it crosses the dielectric, helped by the plated barrels of vias and through-hole pads.
- Both faces lose heat to still air with one coefficient each.
- A part is a flat patch of heat the size of its courtyard, on its own side of the board.
- Copper losses from the supply solve and the losses of fuses and shunts are added in.

Constants: copper 390 W/m/K, FR4 0.8 in plane and 0.3 through it.

Expect about +/-25 percent on temperature rise. The numbers are board temperatures under each part; the part's
own case runs warmer by its package resistance, which is not modelled. Air flow, neighbouring boards and
anything that changes with time are not modelled either.

## supply

The supply copper of every layer is treated as a sheet resistor (1.72e-8 ohm m), and the layers are joined
by the barrels of the vias and plated holes on the supply nets. The source pads are held at the
supply voltage, loads draw fixed currents at their pads, and fuses and shunts are resistors between their pads.
Each supply net gets its own picture so neighbouring nets never short through a shared cell. Copper not joined
to the source is left out.

Results: voltage at every point, current per millimetre of copper width, and the heat the copper makes. As a
guide, about 1 A/mm is comfortable on 35 um copper and several A/mm runs warm.

## crosstalk

For every pixel of a signal track the nearest track of a different signal on the same layer is found, and

    coupling = 1 / (1 + (gap / height)^2)

where height is the distance down to the reference plane. The result is scaled by how fast the neighbour
switches (the speed classes in the config). The two halves of a differential pair (`..._P` / `..._N`) count as
one signal.

The map knows geometry and the speed class. It does not know edge rates, drive strength or termination, and it
ignores coupling between layers. Treat it as a list of places to look.

## words

| word | meaning |
|---|---|
| ambient | the air around the board |
| temperature rise | degrees above ambient; +19 C in 25 C air is 44 C |
| plane | a layer that is mostly one sheet of copper; spreads heat and carries return current |
| via | a plated hole joining layers; it also carries heat between them |
| voltage drop | voltage lost in the copper itself: current times resistance |
| current density | current per millimetre of copper width |
| shunt | a small known resistor in the supply path, used to measure current |
| crosstalk | one signal leaking into a neighbour that runs beside it |
| differential pair | two tracks carrying one signal as a difference; meant to couple with each other |
