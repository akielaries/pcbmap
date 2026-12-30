#pragma once

#include <vector>

namespace pm {

/// board coordinates are millimetres, x to the right and y down, as kicad stores them
struct Vec2 {
  double x = 0.0;
  double y = 0.0;
};

inline Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(Vec2 a, double s) { return {a.x * s, a.y * s}; }

struct Box {
  double x0 = 1e300, y0 = 1e300, x1 = -1e300, y1 = -1e300;

  bool valid() const { return x1 >= x0 && y1 >= y0; }
  void add(Vec2 p);
  void grow(double margin);
};

/// kicad's rotation: positive degrees turn counterclockwise on screen, which with y down
/// is the opposite sign of the textbook formula
Vec2 rotate(Vec2 p, double degrees);

/// points along the arc from start to end that passes through mid, both ends included
/// chord error stays under max_error mm
std::vector<Vec2> arc_points(Vec2 start, Vec2 mid, Vec2 end, double max_error = 0.005);

}  // namespace pm
