#pragma once

#include <string>
#include <utility>
#include <vector>

#include "board/board.h"
#include "config/config.h"
#include "raster/grid.h"

namespace pm {

struct PartHeat {
  std::string ref;
  std::string value;
  double watt = 0.0;
  double rise_c = 0.0;  ///< warmest board cell under the part
  Vec2 centre;
};

struct HeatInput {
  std::vector<Field> copper;                           ///< copper share per layer
  std::vector<std::pair<std::string, double>> parts;   ///< reference, watts
  std::vector<std::pair<int, const Field*>> extra;     ///< layer, watts per cell (copper losses)
};

struct HeatResult {
  std::vector<Field> rise;  ///< degrees above ambient per layer, NaN off the board
  std::vector<PartHeat> parts;
  double heat_in_w = 0.0;
  double heat_out_w = 0.0;  ///< through both faces; equals heat_in when the solve is sound
  double peak_c = 0.0;
  std::vector<std::string> warnings;
};

/// steady state: heat spreads sideways in each layer, crosses the laminate and the plated
/// holes between layers, and leaves through the two faces into still air
HeatResult solve_heat(const Board& board, const Config& cfg, const Grid& cells, const Mask& inside,
                      const HeatInput& input);

}  // namespace pm
