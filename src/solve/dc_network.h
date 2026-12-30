#pragma once

#include <string>
#include <vector>

#include "board/board.h"
#include "config/config.h"
#include "raster/grid.h"
#include "solve/sheet_edges.h"

namespace pm {

/// the supply copper of one layer, cut into cells
struct DcCopper {
  bool used = false;          ///< false: the layer is left out, or has no supply copper at all
  Field fraction;             ///< copper share per cell
  std::vector<int> owner;     ///< which of the supply nets holds the cell (index into nets)
  std::vector<double> sheet;  ///< siemens per square, 0 where there is no copper
};

/// the supply copper of the whole board: one sheet per copper layer, stacked
/// a node number is layer * cells.count() + cell, so a layer's sheet edges, the barrels
/// between layers and the parts that bridge nets can all live in one network
struct DcStack {
  Grid cells;
  std::vector<DcCopper> layers;  ///< one per board copper layer
  std::vector<int> net_ids;      ///< board net index of each configured supply net

  int node(int layer, int cell) const { return layer * cells.count() + cell; }
  /// slot of a board net among the supply nets, -1 when it is not one of them
  int slot_of(int board_net) const;
  /// nearest cell (within 3 mm) on a layer that has copper of this supply net, -1 when none
  int nearest_copper(int layer, Vec2 at, int net_slot) const;
};

/// dc.layer names the only layer to use; empty means every layer
DcStack build_dc_stack(const Board& board, const Config& cfg, const Grid& cells);

/// vias and plated holes on the supply nets, as conductances between the layers they join
void add_barrels(std::vector<Edge>& out, const Board& board, const Config& cfg, const DcStack& stack);

/// nodes where a part's pads touch the supply copper, on whichever layers the pads are
/// net_filter: only pads on this supply net slot (-1: any supply net)
/// numbers: only these pad numbers (empty: all)
std::vector<int> terminal_nodes(const Board& board, const DcStack& stack, const std::string& ref,
                                int net_filter, const std::vector<std::string>& numbers);

}  // namespace pm
