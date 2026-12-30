#include "raster/copper_raster.h"

#include <algorithm>

namespace pm {
namespace {

void draw_primitive(const Pad& pad, const PadPrimitive& prim, const Grid& px, SpanSink& sink) {
  auto place = [&](Vec2 local) { return pad.at + rotate(local, pad.angle); };
  std::vector<Vec2> pts;
  pts.reserve(prim.pts.size());
  for (Vec2 p : prim.pts) {
    pts.push_back(place(p));
  }
  switch (prim.kind) {
    case PadPrimitive::Kind::polygon:
      fill_polygon(px, pts, sink);
      if (prim.width > 0.0) {
        for (size_t k = 0; k < pts.size(); ++k) {
          fill_stroke(px, pts[k], pts[(k + 1) % pts.size()], prim.width, sink);
        }
      }
      break;
    case PadPrimitive::Kind::circle:
      fill_circle(px, pts.front(), prim.radius + prim.width / 2.0, sink);
      break;
    case PadPrimitive::Kind::line:
      for (size_t k = 0; k + 1 < pts.size(); ++k) {
        fill_stroke(px, pts[k], pts[k + 1], prim.width, sink);
      }
      break;
  }
}

}  // namespace

void draw_pad(const Pad& pad, const Grid& px, SpanSink& sink) {
  double shortest = std::min(pad.size.x, pad.size.y);
  switch (pad.shape) {
    case PadShape::circle:
      fill_circle(px, pad.at, pad.size.x / 2.0, sink);
      break;
    case PadShape::rect:
      fill_round_box(px, pad.at, pad.size, 0.0, pad.angle, sink);
      break;
    case PadShape::oval:
      fill_round_box(px, pad.at, pad.size, shortest / 2.0, pad.angle, sink);
      break;
    case PadShape::roundrect:
      fill_round_box(px, pad.at, pad.size, shortest * pad.round_ratio, pad.angle, sink);
      break;
    case PadShape::custom:
      // the anchor is a small pad of its own under the drawn pieces
      if (pad.anchor_circle) {
        fill_circle(px, pad.at, pad.size.x / 2.0, sink);
      } else {
        fill_round_box(px, pad.at, pad.size, 0.0, pad.angle, sink);
      }
      for (const PadPrimitive& prim : pad.primitives) {
        draw_primitive(pad, prim, px, sink);
      }
      break;
  }
}

}  // namespace pm
