#include "board/geometry.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace pm {

void Box::add(Vec2 p) {
  x0 = std::min(x0, p.x);
  y0 = std::min(y0, p.y);
  x1 = std::max(x1, p.x);
  y1 = std::max(y1, p.y);
}

void Box::grow(double margin) {
  x0 -= margin;
  y0 -= margin;
  x1 += margin;
  y1 += margin;
}

Vec2 rotate(Vec2 p, double degrees) {
  if (degrees == 0.0) {
    return p;
  }
  double a = degrees * std::numbers::pi / 180.0;
  double c = std::cos(a), s = std::sin(a);
  return {p.x * c + p.y * s, -p.x * s + p.y * c};
}

std::vector<Vec2> arc_points(Vec2 start, Vec2 mid, Vec2 end, double max_error) {
  // centre of the circle through the three points
  double ax = start.x, ay = start.y, bx = mid.x, by = mid.y, cx = end.x, cy = end.y;
  double d = 2.0 * (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by));
  if (std::abs(d) < 1e-12) {
    return {start, end};  // the points are in line, nothing to bend
  }
  double a2 = ax * ax + ay * ay, b2 = bx * bx + by * by, c2 = cx * cx + cy * cy;
  Vec2 o{(a2 * (by - cy) + b2 * (cy - ay) + c2 * (ay - by)) / d,
         (a2 * (cx - bx) + b2 * (ax - cx) + c2 * (bx - ax)) / d};
  double r = std::hypot(ax - o.x, ay - o.y);

  const double tau = 2.0 * std::numbers::pi;
  double t0 = std::atan2(ay - o.y, ax - o.x);
  double tm = std::atan2(by - o.y, bx - o.x);
  double t1 = std::atan2(cy - o.y, cx - o.x);
  // sweep in the direction that visits mid before end
  double to_mid = std::fmod(tm - t0 + tau, tau);
  double sweep = std::fmod(t1 - t0 + tau, tau);
  if (to_mid > sweep) {
    sweep -= tau;
  }

  double step = 2.0 * std::acos(std::clamp(1.0 - max_error / r, -1.0, 1.0));
  int n = std::max(2, static_cast<int>(std::ceil(std::abs(sweep) / std::max(step, 1e-3))));
  std::vector<Vec2> out;
  out.reserve(n + 1);
  for (int i = 0; i <= n; ++i) {
    double t = t0 + sweep * i / n;
    out.push_back({o.x + r * std::cos(t), o.y + r * std::sin(t)});
  }
  out.front() = start;
  out.back() = end;
  return out;
}

}  // namespace pm
