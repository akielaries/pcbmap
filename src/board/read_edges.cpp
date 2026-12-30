#include "board/reader_parts.h"

#include <cmath>

namespace pm::reader {

void add_graphic_extent(Box& box, const sexpr::Node& n, Vec2 origin, double angle) {
  std::string_view kind = n.head();
  kind.remove_prefix(3);  // drop "gr_" or "fp_"
  double half = stroke_width(n) / 2.0;
  auto add = [&](Vec2 local) {
    Vec2 p = origin + rotate(local, angle);
    box.add({p.x - half, p.y - half});
    box.add({p.x + half, p.y + half});
  };

  if (kind == "line") {
    add(point(n, "start"));
    add(point(n, "end"));
  } else if (kind == "rect") {
    Vec2 a = point(n, "start"), b = point(n, "end");
    add(a);
    add({b.x, a.y});
    add(b);
    add({a.x, b.y});
  } else if (kind == "circle") {
    Vec2 c = point(n, "center"), e = point(n, "end");
    double r = std::hypot(e.x - c.x, e.y - c.y);
    add({c.x - r, c.y - r});
    add({c.x + r, c.y - r});
    add({c.x + r, c.y + r});
    add({c.x - r, c.y + r});
  } else if (kind == "arc") {
    for (Vec2 p : arc_points(point(n, "start"), point(n, "mid"), point(n, "end"), 0.01)) {
      add(p);
    }
  } else if (kind == "poly") {
    if (const sexpr::Node* pts = n.find("pts")) {
      for (const sexpr::Node& p : pts->items) {
        if (p.is("xy")) {
          add({p.num(0), p.num(1)});
        }
      }
    }
  }
}

}  // namespace pm::reader
