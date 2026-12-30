#pragma once

#include <string>
#include <vector>

#include "board/board.h"
#include "config/config.h"
#include "raster/grid.h"

namespace pm {

/// the supply copper of one layer, cut into cells
struct DcCopper {
  Grid cells;
  Field fraction;             ///< copper share per cell
  std::vector<int> owner;     ///< which of the supply nets holds the cell (index into nets)
  std::vector<double> sheet;  ///< siemens per square, 0 where there is no copper
  std::vector<int> net_ids;   ///< board net index of each configured supply net

  /// nearest cell (within 3 mm) that has copper of this supply net; throws when none
  int nearest_copper(Vec2 at, int net_slot, const std::string& what) const;
  /// slot of a board net among the supply nets, -1 when it is not one of them
  int slot_of(int board_net) const;
};

DcCopper build_dc_copper(const Board& board, const DcConfig& dc, double cu_um, const Grid& cells);

/// cells where a part's pads touch the supply copper
/// net_filter: only pads on this supply net slot (-1: any supply net)
/// numbers: only these pad numbers (empty: all)
std::vector<int> terminal_cells(const Board& board, const DcCopper& copper, const std::string& ref,
                                int net_filter, const std::vector<std::string>& numbers);

}  // namespace pm
