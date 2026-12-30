# The maths

Nothing here is exotic. Heat and supply are the same problem: a big network of resistors solved with Ohm's
and Kirchhoff's laws. Crosstalk is geometry and one formula. This page lists the equations, how they are
solved, and the least you have to enter to light each map.

## the grid as a resistor network

The board is cut into square cells (0.5 mm), one node per cell and copper layer. Neighbouring nodes are
joined by a conductance G. For every node, what flows in equals what flows out:

    sum over neighbours of G_ij * (x_i - x_j) + G_ground_i * x_i = inflow_i

Written for all nodes at once this is the linear system

    A x = b

where A is sparse, symmetric and positive definite (a weighted graph Laplacian). The two physical maps only
differ in what the letters stand for:

| | heat | supply |
|---|---|---|
| x | temperature rise (C) | voltage (V) |
| G | thermal conductance (W/K) | electrical conductance (1/ohm) |
| inflow | watts from parts | minus the amps a load draws |
| to ground | loss to air | none; the source pads are held at the supply voltage |

A cell holds the share of its area that is copper (drawn 4x finer, then averaged), so a 0.15 mm track in a
0.5 mm cell conducts as 0.3 of a cell. Two neighbouring cells join through the harmonic mean of their sheet
conductances, which is what two half cells in series give:

    G_ij = 2 * s_i * s_j / (s_i + s_j)

On a square grid the cell size cancels, so s is a sheet value (conductivity times thickness).

## heat

Sideways, copper and its share of laminate conduct side by side:

    s = cover * k_cu * t_cu + k_fr4_xy * t_slab            k_cu = 390, k_fr4_xy = 0.8 W/m/K

Between layers, the dielectric and any via barrels in the cell conduct in parallel:

    G_z = (k_fr4_z * cell_area + k_cu * barrel_area) / d   k_fr4_z = 0.3 W/m/K
    barrel_area = pi * drill * plating                     (a thin tube, 20 um wall)

Both faces lose heat to air (Newton cooling):

    G_air = h * cell_area                                  h = 11 W/m2/K in still air

A part's watts are spread evenly over the cells of its courtyard on its own side. Copper losses from the
supply solve are added cell by cell. The answer is degrees above ambient, and since everything is linear,
doubling every watt doubles every rise.

Why a via helps: one 0.3 mm via through 0.2 mm of dielectric conducts
390 * pi * 0.3e-3 * 20e-6 / 0.2e-3 = 0.037 W/K. The laminate of the whole 0.5 mm cell around it conducts
0.3 * 0.25e-6 / 0.2e-3 = 0.0004 W/K, about a hundred times less.

## supply: current and voltage drop

Only copper on the supply nets takes part, each net with its own picture so neighbours never short.

    s = cover * t_cu / rho                                 rho = 1.72e-8 ohm m
    G_barrel = pi * drill * plating / (rho * length)       vias and plated holes joining layers
    G_bridge = 1 / ohm                                     fuse, shunt, pass transistor

The source pads are pinned at the supply voltage, each load pulls its amps out at its pads, and copper that
never reaches the source is dropped (union-find over the edges). A load given in watts sits behind its own
regulator, so

    I = P / V_supply

which is why currents and drop are highest at the low end of a 9 to 24 V range. From the solved voltages:

    current in an edge      I = G_ij * (V_i - V_j)
    current density         J = |I in the cell| / (cover * cell)     A per mm of copper width
    copper heat             P = G_ij * (V_i - V_j)^2                  fed back into the heat map
    voltage drop            V_supply - V

Hand check for one track: R = rho * L / (w * t). A 20 mm long, 0.25 mm wide, 35 um track is
1.72e-8 * 0.02 / (0.25e-3 * 35e-6) = 39 milliohm, so 0.6 A loses 24 mV in it and runs at 2.4 A/mm.

## solving A x = b

The heat system has about 100 000 nodes per layer.

- Up to 150 000 unknowns: sparse Cholesky (Eigen `SimplicialLDLT`), exact.
- Above that: conjugate gradient with a two-level preconditioner. Level one divides by the diagonal
  (Jacobi). Level two lumps the cells into 4 x 4 blocks per layer, solves that small system exactly and
  adds the result back, which moves heat across the whole board in one step instead of one cell per
  iteration. Stops at a residual of 1e-7.

## crosstalk

Signal tracks are drawn at 1/8 mm per pixel, each pixel holding its net. The nearest other net is found by
growing the picture one pixel at a time (a 3 x 3 max and min filter); the step at which a pixel first sees a
different net is its gap. Then

    coupling = speed / (1 + (gap / height)^2)

height is the distance to the reference plane and speed is 1 for fast nets, 0.25 for slow buses (I2C, UART,
CAN) and 0 for static lines (reset, enable, LED), picked by name. The formula is the usual rule of thumb for
microstrip coupling: at gap = height it is 0.5, at three heights 0.1. Pairs are ranked by

    score = sum of coupling * length run together

The two halves of a `_P` / `_N` pair count as one signal.

## what to enter for each map

| map | least you need |
|---|---|
| crosstalk | nothing |
| heat | watts on at least one part |
| current, voltage drop | supply voltage on the input connector, an ohm value on every fuse or pass transistor in the path, amps or watts on at least one load |

Or press "Guess the rest" in Edit > Part Inputs and correct what you know better.

Example for a board fed with a fixed 12 V (the compute board):

| part | Heat (W) | Draws (A) | Supply in (V) | Series (ohm) |
|---|---|---|---|---|
| J1, input jack | | | 12 | |
| F1, fuse | | | | 0.05 |
| Q1, pass transistor | | | | 0.013 |
| R2, shunt | | | | 0.01 |
| U2, buck regulator | 0.4 | 4.5W | | |
| U3, buck regulator | 0.4 | 3W | | |
| U100, FPGA | 1.5 | | | |

Example for a board with a supply range (the backplane): J1 `9-24`, the fuse's ohms, and each slot connector
either in amps (`0.6`, the same at any voltage) or in watts (`7.2W`, more amps at 9 V than at 24 V).

Where the numbers come from:

- Heat of a regulator: P_out * (1 / efficiency - 1). A buck making 4 W at 90 percent loses 0.44 W.
- Heat of a linear regulator: (V_in - V_out) * I.
- Heat of a chip: V * I from the data sheet's typical supply current.
- Draws: what the part takes from the input supply. For a regulator that is P_out / efficiency, in watts.
- Series: the fuse's cold resistance or the transistor's R_ds(on) from the data sheet.

More examples and the JSON form: [config.md](config.md). Limits of the model: [model.md](model.md).
