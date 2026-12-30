#include "board/reader_parts.h"

#include <algorithm>

namespace pm::reader {

void read_segment(Context& ctx, const sexpr::Node& n) {
  Track t;
  t.a = point(n, "start");
  t.b = point(n, "end");
  t.width = stroke_width(n);
  t.layer = layer_of(ctx, n);
  t.net = net_of(ctx, n);
  if (t.layer >= 0) {
    ctx.board.tracks.push_back(t);
  }
}

void read_arc(Context& ctx, const sexpr::Node& n) {
  ArcTrack a;
  a.start = point(n, "start");
  a.mid = point(n, "mid");
  a.end = point(n, "end");
  a.width = stroke_width(n);
  a.layer = layer_of(ctx, n);
  a.net = net_of(ctx, n);
  if (a.layer >= 0) {
    ctx.board.arcs.push_back(a);
  }
}

void read_via(Context& ctx, const sexpr::Node& n) {
  Via v;
  v.at = point(n, "at");
  if (const sexpr::Node* s = n.find("size")) {
    v.size = s->num(0);
  }
  if (const sexpr::Node* d = n.find("drill")) {
    v.drill = d->num(0);
  }
  v.net = net_of(ctx, n);
  int last = static_cast<int>(ctx.board.copper_layers.size()) - 1;
  v.top = 0;
  v.bottom = last;
  if (const sexpr::Node* layers = n.find("layers")) {
    int a = ctx.board.layer_index(std::string(layers->arg(0)));
    int b = ctx.board.layer_index(std::string(layers->arg(1)));
    if (a >= 0 && b >= 0) {
      v.top = std::min(a, b);
      v.bottom = std::max(a, b);
    }
  }
  ctx.board.vias.push_back(v);
}

}  // namespace pm::reader
