#pragma once

#include <string>
#include <vector>

#include "board/board.h"
#include "config/config.h"
#include "raster/grid.h"

namespace pm {

/// two signals that run side by side, seen from the first one
struct CoupledPair {
  std::string victim, aggressor;
  int layer = 0;
  double score = 0.0;      ///< mm run together, weighted by coupling and aggressor speed
  double length_mm = 0.0;  ///< mm run together
  double gap_mm = 0.0;     ///< closest approach
};

struct CrosstalkResult {
  Grid pixels;                     ///< fine grid the coupling maps are drawn on
  std::vector<Field> coupling;     ///< per layer, 0..1 on track pixels and NaN elsewhere
  std::vector<CoupledPair> pairs;  ///< strongest first, each pair listed once per layer
};

/// coupling = 1 / (1 + (gap / height)^2): tracks closer together than their height above
/// the reference plane talk to each other, tracks far apart compared with it do not
CrosstalkResult solve_crosstalk(const Board& board, const CrosstalkConfig& xt, const Grid& cells);

}  // namespace pm
