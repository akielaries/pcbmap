#pragma once

#include <cstdint>
#include <vector>

#include "board/geometry.h"

namespace pm {

struct Board;

/// a regular grid laid over the board; used both for solver cells and for drawing pixels
struct Grid {
  double x0 = 0.0, y0 = 0.0;  ///< top-left corner in board mm
  double cell = 0.5;          ///< side of one cell, mm
  int nx = 0, ny = 0;

  int count() const { return nx * ny; }
  int index(int i, int j) const { return j * nx + i; }
  double center_x(int i) const { return x0 + (i + 0.5) * cell; }
  double center_y(int j) const { return y0 + (j + 0.5) * cell; }
  double width() const { return nx * cell; }
  double height() const { return ny * cell; }

  /// column and row holding a point, clamped onto the grid
  int col(double x) const;
  int row(double y) const;

  /// the same area cut into factor x factor smaller cells
  Grid refined(int factor) const;
};

/// one value per grid cell, row by row; NaN means "nothing here"
struct Field {
  int nx = 0, ny = 0;
  std::vector<float> v;

  Field() = default;
  Field(int nx_, int ny_, float fill = 0.0f) : nx(nx_), ny(ny_), v(static_cast<size_t>(nx_) * ny_, fill) {}
  float& at(int i, int j) { return v[static_cast<size_t>(j) * nx + i]; }
  float at(int i, int j) const { return v[static_cast<size_t>(j) * nx + i]; }
};

using Mask = std::vector<uint8_t>;

/// a compact picture, one byte per pixel; used for the sharp copper image the viewer shows
struct Image8 {
  int nx = 0, ny = 0;
  std::vector<uint8_t> v;
};

/// grid over the board outline plus a 2 mm margin
Grid board_grid(const Board& board, double cell_mm);

/// average (or max) over factor x factor blocks; NaN cells are skipped
Field shrink_mean(const Field& f, int factor);
Field shrink_max(const Field& f, int factor);

}  // namespace pm
