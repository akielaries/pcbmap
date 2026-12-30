#include "solve/xt_gap.h"

#include <algorithm>
#include <limits>

namespace pm {

IdImage::IdImage(const Grid& pixels)
    : px_(pixels), id_(static_cast<size_t>(pixels.count()), 0), width_(static_cast<size_t>(pixels.count()), 0.0f) {}

void IdImage::set_pen(int id, float width_px) {
  pen_id_ = id;
  pen_width_ = width_px;
}

void IdImage::span(int y, int x0, int x1) {
  size_t row = static_cast<size_t>(y) * px_.nx;
  std::fill(id_.begin() + row + x0, id_.begin() + row + x1 + 1, pen_id_);
  std::fill(width_.begin() + row + x0, width_.begin() + row + x1 + 1, pen_width_);
}

namespace {

// grows every pixel into its 3x3 neighbourhood, keeping the larger (or smaller) value
template <class Pick>
void grow(std::vector<int32_t>& img, std::vector<int32_t>& tmp, int nx, int ny, Pick pick) {
  for (int j = 0; j < ny; ++j) {
    const int32_t* row = img.data() + static_cast<size_t>(j) * nx;
    int32_t* out = tmp.data() + static_cast<size_t>(j) * nx;
    for (int i = 0; i < nx; ++i) {
      int32_t v = row[i];
      if (i > 0) {
        v = pick(v, row[i - 1]);
      }
      if (i + 1 < nx) {
        v = pick(v, row[i + 1]);
      }
      out[i] = v;
    }
  }
  for (int j = 0; j < ny; ++j) {
    const int32_t* mid = tmp.data() + static_cast<size_t>(j) * nx;
    const int32_t* up = j > 0 ? mid - nx : mid;
    const int32_t* down = j + 1 < ny ? mid + nx : mid;
    int32_t* out = img.data() + static_cast<size_t>(j) * nx;
    for (int i = 0; i < nx; ++i) {
      out[i] = pick(mid[i], pick(up[i], down[i]));
    }
  }
}

}  // namespace

Neighbours nearest_other_track(const IdImage& image, int reach_px) {
  const std::vector<int32_t>& id = image.ids();
  int nx = image.pixels().nx, ny = image.pixels().ny;
  size_t n = id.size();

  // two copies of the id picture, one spreading the highest id outward and one the
  // lowest. a track pixel has found a neighbour as soon as either differs from its own id
  const int32_t none = std::numeric_limits<int32_t>::max();
  std::vector<int32_t> high = id, low(n), tmp(n);
  for (size_t k = 0; k < n; ++k) {
    low[k] = id[k] > 0 ? id[k] : none;
  }

  Neighbours out;
  out.other.assign(n, 0);
  out.gap_px.assign(n, 0.0f);
  for (int r = 1; r <= reach_px; ++r) {
    grow(high, tmp, nx, ny, [](int32_t a, int32_t b) { return std::max(a, b); });
    grow(low, tmp, nx, ny, [](int32_t a, int32_t b) { return std::min(a, b); });
    for (size_t k = 0; k < n; ++k) {
      if (id[k] == 0 || out.other[k] != 0) {
        continue;
      }
      if (high[k] != id[k]) {
        out.other[k] = high[k];
        out.gap_px[k] = static_cast<float>(r);
      } else if (low[k] != id[k]) {
        out.other[k] = low[k];
        out.gap_px[k] = static_cast<float>(r);
      }
    }
  }
  return out;
}

}  // namespace pm
