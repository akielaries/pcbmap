#pragma once

#include <cstdint>
#include <vector>

#include "raster/shapes.h"

namespace pm {

/// a picture of signal tracks where each pixel holds the group id of the track on it
/// (0: no track) and how wide that track is, in pixels
class IdImage : public SpanSink {
 public:
  explicit IdImage(const Grid& pixels);

  /// what the following spans will write
  void set_pen(int id, float width_px);
  void span(int y, int x0, int x1) override;

  const Grid& pixels() const { return px_; }
  const std::vector<int32_t>& ids() const { return id_; }
  const std::vector<float>& widths() const { return width_; }

 private:
  Grid px_;
  std::vector<int32_t> id_;
  std::vector<float> width_;
  int32_t pen_id_ = 0;
  float pen_width_ = 1.0f;
};

struct Neighbours {
  std::vector<int32_t> other;  ///< group id of the nearest different track, 0 when none in reach
  std::vector<float> gap_px;   ///< how far away it is
};

/// for every track pixel, the closest pixel of another group within reach_px
Neighbours nearest_other_track(const IdImage& image, int reach_px);

}  // namespace pm
