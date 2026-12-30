#include "raster/copper_raster.h"

#include "raster/coverage.h"

namespace pm {

void draw_track(const Track& t, const Grid& px, SpanSink& sink) {
  fill_stroke(px, t.a, t.b, t.width, sink);
}

void draw_arc(const ArcTrack& a, const Grid& px, SpanSink& sink) {
  std::vector<Vec2> pts = arc_points(a.start, a.mid, a.end);
  for (size_t k = 0; k + 1 < pts.size(); ++k) {
    fill_stroke(px, pts[k], pts[k + 1], a.width, sink);
  }
}

void draw_copper(const Board& board, const CopperQuery& q, const Grid& px, SpanSink& sink) {
  for (const ZoneFill& fill : board.fills) {
    if (fill.layer == q.layer && q.wants(fill.net)) {
      fill_polygon(px, fill.pts, sink);
    }
  }
  for (const Track& t : board.tracks) {
    if (t.layer == q.layer && q.wants(t.net)) {
      draw_track(t, px, sink);
    }
  }
  for (const ArcTrack& a : board.arcs) {
    if (a.layer == q.layer && q.wants(a.net)) {
      draw_arc(a, px, sink);
    }
  }
  for (const Via& v : board.vias) {
    if (q.layer >= v.top && q.layer <= v.bottom && q.wants(v.net)) {
      fill_circle(px, v.at, v.size / 2.0, sink);
    }
  }
  for (const Footprint& fp : board.footprints) {
    for (const Pad& pad : fp.pads) {
      // unplated holes carry no copper even though kicad lists them on the copper layers
      if (pad.kind != PadKind::np_thru_hole && pad.on_layer(q.layer) && q.wants(pad.net)) {
        draw_pad(pad, px, sink);
      }
    }
  }
}

Field copper_fraction(const Board& board, const CopperQuery& query, const Grid& cells, int oversample) {
  Coverage cover(cells.refined(oversample));
  draw_copper(board, query, cover.pixels(), cover);
  return cover.fraction(oversample);
}

}  // namespace pm
