#pragma once

#include <span>

#include "raster/grid.h"

namespace pm {

/// receives the pixels a shape covers, one horizontal run at a time (x1 inclusive)
/// lets the same shape code fill a copper mask, a net-id image, or anything else
class SpanSink {
 public:
  virtual ~SpanSink() = default;
  virtual void span(int y, int x0, int x1) = 0;
};

// all shapes are given in board mm and sampled at pixel centres of the grid

void fill_polygon(const Grid& px, std::span<const Vec2> pts, SpanSink& sink);
void fill_circle(const Grid& px, Vec2 centre, double radius, SpanSink& sink);

/// a line with thickness and round ends, which is what a track is
void fill_stroke(const Grid& px, Vec2 a, Vec2 b, double width, SpanSink& sink);

/// a box turned by angle degrees with corners rounded by radius: covers rect (radius 0),
/// roundrect and oval (radius = half the short side) pads in one go
void fill_round_box(const Grid& px, Vec2 centre, Vec2 size, double radius, double angle, SpanSink& sink);

}  // namespace pm
