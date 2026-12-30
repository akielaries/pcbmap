#include <numbers>

#include "board/geometry.h"
#include "check.h"
#include "raster/coverage.h"

namespace {

double area_mm2(const pm::Coverage& c) {
  double px = c.pixels().cell;
  double sum = 0.0;
  for (float f : c.fraction(1).v) {
    sum += f;
  }
  return sum * px * px;
}

}  // namespace

int main() {
  using namespace pm;
  Grid px{0.0, 0.0, 0.02, 1000, 1000};  // 20 x 20 mm at 50 px/mm
  const double pi = std::numbers::pi;

  Coverage circle(px);
  fill_circle(px, {10, 10}, 3.0, circle);
  CHECK_NEAR(area_mm2(circle), pi * 9.0, 0.05);

  // a track is a rectangle plus two half discs, whatever its direction
  Coverage track(px);
  fill_stroke(px, {4, 5}, {14, 12}, 1.0, track);
  double len = std::hypot(10.0, 7.0);
  CHECK_NEAR(area_mm2(track), len * 1.0 + pi * 0.25, 0.05);

  Coverage box(px);
  fill_round_box(px, {10, 10}, {6, 4}, 0.0, 30.0, box);
  CHECK_NEAR(area_mm2(box), 24.0, 0.05);

  Coverage round(px);
  fill_round_box(px, {10, 10}, {6, 4}, 1.0, 30.0, round);
  CHECK_NEAR(area_mm2(round), 24.0 - (4.0 - pi) * 1.0, 0.05);

  // an L shape, to make sure concave outlines fill properly
  Coverage poly(px);
  Vec2 ell[] = {{2, 2}, {8, 2}, {8, 4}, {4, 4}, {4, 8}, {2, 8}};
  fill_polygon(px, ell, poly);
  CHECK_NEAR(area_mm2(poly), 20.0, 0.05);

  // kicad turns counterclockwise on screen: +90 takes +x to "up", which is -y
  Vec2 r = rotate({1, 0}, 90.0);
  CHECK_NEAR(r.x, 0.0, 1e-12);
  CHECK_NEAR(r.y, -1.0, 1e-12);

  // quarter circle of radius 5 around the origin
  std::vector<Vec2> arc = arc_points({5, 0}, {5 * std::cos(pi / 4), 5 * std::sin(pi / 4)}, {0, 5});
  for (Vec2 p : arc) {
    CHECK_NEAR(std::hypot(p.x, p.y), 5.0, 1e-9);
  }
  CHECK(arc.size() > 4);
  return test_result();
}
