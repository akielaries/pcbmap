#include "raster/shapes.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace pm {
namespace {

struct Crossing {
  int row;
  float x;
};

// first pixel whose centre is at or right of x, in pixel units
int first_centre(double x) {
  return static_cast<int>(std::ceil(x - 0.5));
}

}  // namespace

void fill_polygon(const Grid& px, std::span<const Vec2> pts, SpanSink& sink) {
  if (pts.size() < 3) {
    return;
  }
  // collect where each edge crosses each row's centre line, then fill between pairs
  // (even-odd rule, which also copes with the slits kicad cuts for holes)
  std::vector<Crossing> hits;
  double s = 1.0 / px.cell;
  for (size_t k = 0; k < pts.size(); ++k) {
    Vec2 p = (pts[k] - Vec2{px.x0, px.y0}) * s;
    Vec2 q = (pts[(k + 1) % pts.size()] - Vec2{px.x0, px.y0}) * s;
    if (p.y == q.y) {
      continue;
    }
    if (p.y > q.y) {
      std::swap(p, q);
    }
    int j0 = std::max(0, first_centre(p.y));
    int j1 = std::min(px.ny - 1, first_centre(q.y) - 1);
    double slope = (q.x - p.x) / (q.y - p.y);
    for (int j = j0; j <= j1; ++j) {
      hits.push_back({j, static_cast<float>(p.x + (j + 0.5 - p.y) * slope)});
    }
  }
  std::sort(hits.begin(), hits.end(), [](const Crossing& a, const Crossing& b) {
    return a.row != b.row ? a.row < b.row : a.x < b.x;
  });
  for (size_t k = 0; k + 1 < hits.size(); k += 2) {
    if (hits[k].row != hits[k + 1].row) {
      --k;  // an unpaired crossing (degenerate outline): resync on the next row
      continue;
    }
    int i0 = std::max(0, first_centre(hits[k].x));
    int i1 = std::min(px.nx - 1, first_centre(hits[k + 1].x) - 1);
    if (i0 <= i1) {
      sink.span(hits[k].row, i0, i1);
    }
  }
}

void fill_circle(const Grid& px, Vec2 centre, double radius, SpanSink& sink) {
  double s = 1.0 / px.cell;
  double cx = (centre.x - px.x0) * s, cy = (centre.y - px.y0) * s, r = radius * s;
  int j0 = std::max(0, first_centre(cy - r));
  int j1 = std::min(px.ny - 1, first_centre(cy + r) - 1);
  for (int j = j0; j <= j1; ++j) {
    double dy = j + 0.5 - cy;
    double half = std::sqrt(std::max(0.0, r * r - dy * dy));
    int i0 = std::max(0, first_centre(cx - half));
    int i1 = std::min(px.nx - 1, first_centre(cx + half) - 1);
    if (i0 <= i1) {
      sink.span(j, i0, i1);
    }
  }
}

void fill_stroke(const Grid& px, Vec2 a, Vec2 b, double width, SpanSink& sink) {
  double r = width / 2.0;
  fill_circle(px, a, r, sink);
  double len = std::hypot(b.x - a.x, b.y - a.y);
  if (len < 1e-9) {
    return;
  }
  fill_circle(px, b, r, sink);
  // the straight body between the two round ends
  Vec2 n{-(b.y - a.y) / len * r, (b.x - a.x) / len * r};
  Vec2 body[4] = {a + n, b + n, b - n, a - n};
  fill_polygon(px, body, sink);
}

void fill_round_box(const Grid& px, Vec2 centre, Vec2 size, double radius, double angle, SpanSink& sink) {
  double hx = size.x / 2.0, hy = size.y / 2.0;
  double r = std::clamp(radius, 0.0, std::min(hx, hy));
  auto place = [&](double x, double y) { return centre + rotate({x, y}, angle); };
  auto box = [&](double bx, double by) {
    Vec2 quad[4] = {place(-bx, -by), place(bx, -by), place(bx, by), place(-bx, by)};
    fill_polygon(px, quad, sink);
  };
  if (r <= 0.0) {
    box(hx, hy);
    return;
  }
  // a plus sign of two boxes, with a circle filling each corner
  box(hx, hy - r);
  box(hx - r, hy);
  for (double sx : {-1.0, 1.0}) {
    for (double sy : {-1.0, 1.0}) {
      fill_circle(px, place(sx * (hx - r), sy * (hy - r)), r, sink);
    }
  }
}

}  // namespace pm
