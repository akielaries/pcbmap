#include "raster/grid.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "board/board.h"

namespace pm {

int Grid::col(double x) const {
  return std::clamp(static_cast<int>((x - x0) / cell), 0, nx - 1);
}

int Grid::row(double y) const {
  return std::clamp(static_cast<int>((y - y0) / cell), 0, ny - 1);
}

Grid Grid::refined(int factor) const {
  return {x0, y0, cell / factor, nx * factor, ny * factor};
}

Grid board_grid(const Board& board, double cell_mm) {
  Box box = board.edges;
  box.grow(2.0);
  Grid g;
  g.x0 = box.x0;
  g.y0 = box.y0;
  g.cell = cell_mm;
  g.nx = static_cast<int>(std::ceil((box.x1 - box.x0) / cell_mm));
  g.ny = static_cast<int>(std::ceil((box.y1 - box.y0) / cell_mm));
  return g;
}

Field shrink_mean(const Field& f, int factor) {
  Field out(f.nx / factor, f.ny / factor);
  for (int j = 0; j < out.ny; ++j) {
    for (int i = 0; i < out.nx; ++i) {
      double sum = 0.0;
      int n = 0;
      for (int dj = 0; dj < factor; ++dj) {
        for (int di = 0; di < factor; ++di) {
          float x = f.at(i * factor + di, j * factor + dj);
          if (!std::isnan(x)) {
            sum += x;
            ++n;
          }
        }
      }
      out.at(i, j) = n > 0 ? static_cast<float>(sum / n) : std::numeric_limits<float>::quiet_NaN();
    }
  }
  return out;
}

Field shrink_max(const Field& f, int factor) {
  Field out(f.nx / factor, f.ny / factor, std::numeric_limits<float>::quiet_NaN());
  for (int j = 0; j < out.ny; ++j) {
    for (int i = 0; i < out.nx; ++i) {
      float best = std::numeric_limits<float>::quiet_NaN();
      for (int dj = 0; dj < factor; ++dj) {
        for (int di = 0; di < factor; ++di) {
          float x = f.at(i * factor + di, j * factor + dj);
          if (!std::isnan(x) && !(best >= x)) {
            best = x;
          }
        }
      }
      out.at(i, j) = best;
    }
  }
  return out;
}

}  // namespace pm
