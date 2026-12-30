#include "raster/coverage.h"

#include <cstring>

namespace pm {

Coverage::Coverage(const Grid& pixels) : px_(pixels), on_(static_cast<size_t>(pixels.count()), 0) {}

void Coverage::span(int y, int x0, int x1) {
  std::memset(on_.data() + static_cast<size_t>(y) * px_.nx + x0, 1, static_cast<size_t>(x1 - x0 + 1));
}

Field Coverage::fraction(int factor) const {
  Field out(px_.nx / factor, px_.ny / factor);
  float scale = 1.0f / static_cast<float>(factor * factor);
  for (int j = 0; j < out.ny; ++j) {
    for (int dj = 0; dj < factor; ++dj) {
      const uint8_t* row = on_.data() + static_cast<size_t>(j * factor + dj) * px_.nx;
      for (int i = 0; i < out.nx; ++i) {
        int sum = 0;
        for (int di = 0; di < factor; ++di) {
          sum += row[i * factor + di];
        }
        out.at(i, j) += static_cast<float>(sum) * scale;
      }
    }
  }
  return out;
}

Image8 Coverage::image(int factor) const {
  Image8 out{px_.nx / factor, px_.ny / factor, {}};
  out.v.resize(static_cast<size_t>(out.nx) * out.ny);
  int full = factor * factor;
  for (int j = 0; j < out.ny; ++j) {
    for (int i = 0; i < out.nx; ++i) {
      int sum = 0;
      for (int dj = 0; dj < factor; ++dj) {
        const uint8_t* row = on_.data() + static_cast<size_t>(j * factor + dj) * px_.nx + i * factor;
        for (int di = 0; di < factor; ++di) {
          sum += row[di];
        }
      }
      out.v[static_cast<size_t>(j) * out.nx + i] = static_cast<uint8_t>(sum * 255 / full);
    }
  }
  return out;
}

}  // namespace pm
