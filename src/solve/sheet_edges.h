#pragma once

#include <vector>

#include "raster/grid.h"

namespace pm {

/// a conductance between two nodes; electrical (siemens) or thermal (W/K), same maths
struct Edge {
  int a = 0, b = 0;
  double g = 0.0;
};

/// links every cell of a sheet to its right and lower neighbour
/// sheet holds the conductance per square of each cell; two cells in series give the
/// harmonic mean. cells outside the mask, with no conductance, or (when owner is given)
/// belonging to different owners stay unconnected. offset shifts the node numbers
void add_sheet_edges(std::vector<Edge>& out, const Grid& g, const std::vector<double>& sheet,
                     const Mask& inside, const std::vector<int>* owner, int offset);

inline double series(double ga, double gb) {
  return ga > 0.0 && gb > 0.0 ? 2.0 * ga * gb / (ga + gb) : 0.0;
}

}  // namespace pm
