#pragma once

#include <unordered_set>

#include "board/board.h"
#include "raster/shapes.h"

namespace pm {

/// which copper to draw: a layer, and optionally only certain nets
struct CopperQuery {
  int layer = 0;
  const std::unordered_set<int>* nets = nullptr;  ///< null: every net

  bool wants(int net) const { return nets == nullptr || nets->count(net) > 0; }
};

/// draws zone fills, tracks, vias and pads of one layer into the sink
void draw_copper(const Board& board, const CopperQuery& query, const Grid& px, SpanSink& sink);

/// single items, for callers that need to treat them differently (crosstalk)
void draw_track(const Track& t, const Grid& px, SpanSink& sink);
void draw_arc(const ArcTrack& a, const Grid& px, SpanSink& sink);
void draw_pad(const Pad& pad, const Grid& px, SpanSink& sink);

/// copper share of every cell, sampled on a grid `oversample` times finer
Field copper_fraction(const Board& board, const CopperQuery& query, const Grid& cells, int oversample);

}  // namespace pm
