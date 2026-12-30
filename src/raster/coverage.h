#pragma once

#include "raster/shapes.h"

namespace pm {

/// a one-bit picture of copper: shapes drawn into it mark pixels as covered
class Coverage : public SpanSink {
 public:
  explicit Coverage(const Grid& pixels);

  void span(int y, int x0, int x1) override;
  const Grid& pixels() const { return px_; }

  /// share of covered pixels in each block of factor x factor, 0..1
  Field fraction(int factor) const;
  /// the same as a picture: 0..255 per block of factor x factor
  Image8 image(int factor) const;

 private:
  Grid px_;
  std::vector<uint8_t> on_;
};

}  // namespace pm
