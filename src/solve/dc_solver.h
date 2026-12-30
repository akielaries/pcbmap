#pragma once

#include <string>
#include <vector>

#include "board/board.h"
#include "config/config.h"
#include "raster/grid.h"

namespace pm {

struct LumpedLoss {
  std::string ref;
  double amp = 0.0;
  double watt = 0.0;
};

struct DcResult {
  int layer = 0;
  Field volt;     ///< NaN where there is no supply copper tied to the source
  Field density;  ///< amps per mm of copper width, NaN off the copper
  Field heat;     ///< watts made in each cell by the current
  double total_amp = 0.0;
  double copper_heat_w = 0.0;
  double worst_drop_mv = 0.0;
  std::vector<LumpedLoss> lumped;  ///< what the fuse and shunts carry and burn
};

/// pushes the configured load currents from the source through the supply copper
DcResult solve_dc(const Board& board, const Config& cfg, const Grid& cells, const Mask& inside);

}  // namespace pm
