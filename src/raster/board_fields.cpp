#include "raster/board_fields.h"

#include <numbers>

namespace pm {

Mask board_mask(const Board& board, const Grid& g) {
  Mask inside(static_cast<size_t>(g.count()), 0);
  const Box& e = board.edges;
  for (int j = 0; j < g.ny; ++j) {
    double y = g.center_y(j);
    for (int i = 0; i < g.nx; ++i) {
      double x = g.center_x(i);
      inside[g.index(i, j)] = x >= e.x0 && x <= e.x1 && y >= e.y0 && y <= e.y1;
    }
  }
  return inside;
}

Field barrel_area(const Board& board, const Grid& g, double plating_um) {
  Field area(g.nx, g.ny);
  double wall = plating_um * 1e-6;
  // a barrel is a thin tube: circumference times wall thickness
  auto add = [&](Vec2 at, double drill_mm) {
    area.at(g.col(at.x), g.row(at.y)) += static_cast<float>(std::numbers::pi * drill_mm * 1e-3 * wall);
  };
  for (const Via& v : board.vias) {
    add(v.at, v.drill);
  }
  for (const Footprint& fp : board.footprints) {
    for (const Pad& pad : fp.pads) {
      if (pad.kind == PadKind::thru_hole && pad.drill > 0.0) {
        add(pad.at, pad.drill);
      }
    }
  }
  return area;
}

}  // namespace pm
