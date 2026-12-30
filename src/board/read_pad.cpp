#include "board/reader_parts.h"

#include <cmath>

namespace pm::reader {
namespace {

PadShape shape_from(std::string_view s) {
  if (s == "circle") {
    return PadShape::circle;
  }
  if (s == "oval") {
    return PadShape::oval;
  }
  if (s == "roundrect") {
    return PadShape::roundrect;
  }
  if (s == "custom") {
    return PadShape::custom;
  }
  return PadShape::rect;  // trapezoids and chamfered pads are close enough to their box
}

PadKind kind_from(std::string_view s) {
  if (s == "thru_hole") {
    return PadKind::thru_hole;
  }
  if (s == "np_thru_hole") {
    return PadKind::np_thru_hole;
  }
  if (s == "connect") {
    return PadKind::connect;
  }
  return PadKind::smd;
}

uint32_t layer_mask(const Board& board, const sexpr::Node& layers) {
  int count = static_cast<int>(board.copper_layers.size());
  uint32_t all = count >= 32 ? ~0u : ((1u << count) - 1u);
  uint32_t mask = 0;
  for (size_t i = 0; i < layers.arg_count(); ++i) {
    std::string_view name = layers.arg(i);
    if (name == "*.Cu") {
      mask |= all;
    } else if (name == "F&B.Cu") {
      mask |= 1u | (1u << (count - 1));
    } else {
      int k = board.layer_index(std::string(name));
      if (k >= 0) {
        mask |= 1u << k;
      }
    }
  }
  return mask;
}

std::vector<Vec2> points(const sexpr::Node& n) {
  std::vector<Vec2> out;
  if (const sexpr::Node* pts = n.find("pts")) {
    for (const sexpr::Node& p : pts->items) {
      if (p.is("xy")) {
        out.push_back({p.num(0), p.num(1)});
      }
    }
  }
  return out;
}

void read_primitives(Pad& pad, const sexpr::Node& prims) {
  for (const sexpr::Node& n : prims.items) {
    PadPrimitive prim;
    prim.width = stroke_width(n);
    if (n.is("gr_poly")) {
      prim.kind = PadPrimitive::Kind::polygon;
      prim.pts = points(n);
    } else if (n.is("gr_circle")) {
      Vec2 c = point(n, "center"), e = point(n, "end");
      prim.kind = PadPrimitive::Kind::circle;
      prim.pts = {c};
      prim.radius = std::hypot(e.x - c.x, e.y - c.y);
    } else if (n.is("gr_line")) {
      prim.kind = PadPrimitive::Kind::line;
      prim.pts = {point(n, "start"), point(n, "end")};
    } else if (n.is("gr_rect")) {
      Vec2 a = point(n, "start"), b = point(n, "end");
      prim.kind = PadPrimitive::Kind::polygon;
      prim.pts = {a, {b.x, a.y}, b, {a.x, b.y}};
    } else if (n.is("gr_arc")) {
      prim.kind = PadPrimitive::Kind::line;
      prim.pts = arc_points(point(n, "start"), point(n, "mid"), point(n, "end"));
    } else {
      continue;
    }
    pad.primitives.push_back(std::move(prim));
  }
}

}  // namespace

Pad read_pad(Context& ctx, const sexpr::Node& n, const Footprint& fp) {
  Pad pad;
  pad.number = n.arg(0);
  pad.kind = kind_from(n.arg(1));
  pad.shape = shape_from(n.arg(2));
  if (const sexpr::Node* at = n.find("at")) {
    // the position is in the footprint's frame, but the angle is stored absolute
    pad.at = fp.at + rotate({at->num(0), at->num(1)}, fp.angle);
    pad.angle = at->num(2);
  } else {
    pad.at = fp.at;
  }
  if (const sexpr::Node* size = n.find("size")) {
    pad.size = {size->num(0), size->num(1)};
  }
  if (const sexpr::Node* drill = n.find("drill")) {
    // (drill 1.0) or (drill oval 1.0 2.0): the first number is what we want either way
    pad.drill = drill->arg(0) == "oval" ? drill->num(1) : drill->num(0);
  }
  if (const sexpr::Node* r = n.find("roundrect_rratio")) {
    pad.round_ratio = r->num(0);
  }
  if (const sexpr::Node* layers = n.find("layers")) {
    pad.layer_mask = layer_mask(ctx.board, *layers);
  }
  if (const sexpr::Node* options = n.find("options")) {
    const sexpr::Node* anchor = options->find("anchor");
    pad.anchor_circle = anchor && anchor->arg(0) == "circle";
  }
  if (const sexpr::Node* prims = n.find("primitives")) {
    read_primitives(pad, *prims);
  }
  pad.net = net_of(ctx, n);
  return pad;
}

}  // namespace pm::reader
