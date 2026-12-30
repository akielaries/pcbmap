#include "board/reader_parts.h"

namespace pm::reader {

// only the stored fills matter here: they are the copper kicad actually poured
// the zone's own outline is just the area the user drew
void read_zone(Context& ctx, const sexpr::Node& n) {
  if (n.find("keepout")) {
    return;
  }
  int net = net_of(ctx, n);
  for (const sexpr::Node& child : n.items) {
    if (!child.is("filled_polygon")) {
      continue;
    }
    const sexpr::Node* pts = child.find("pts");
    ZoneFill fill;
    fill.layer = layer_of(ctx, child);
    fill.net = net;
    if (!pts || fill.layer < 0) {
      continue;
    }
    fill.pts.reserve(pts->items.size());
    for (const sexpr::Node& p : pts->items) {
      if (p.is("xy")) {
        fill.pts.push_back({p.num(0), p.num(1)});
      }
    }
    if (fill.pts.size() >= 3) {
      ctx.board.fills.push_back(std::move(fill));
    }
  }
}

}  // namespace pm::reader
