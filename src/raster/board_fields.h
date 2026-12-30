#pragma once

#include "board/board.h"
#include "raster/grid.h"

namespace pm {

/// 1 for cells whose centre lies inside the board outline's bounding box
/// good for rectangular boards; odd outlines will need the real polygon later
Mask board_mask(const Board& board, const Grid& cells);

/// copper cross-section (m2) of the plated barrels in each cell: vias and plated part holes
/// this is the metal that carries heat from one layer to the next
Field barrel_area(const Board& board, const Grid& cells, double plating_um);

}  // namespace pm
