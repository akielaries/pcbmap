#include "check.h"
#include "solve/linear_system.h"

// a copper strip of known resistance: 20 squares long, 4 wide, 1 siemens per square
// feeding 2 A through it must drop 2 A * (19 squares / 4) ohm between the two ends
int main() {
  using namespace pm;
  Grid g{0.0, 0.0, 1.0, 20, 4};
  std::vector<double> sheet(g.count(), 1.0);
  Mask inside(g.count(), 1);

  Network net(g.count());
  add_sheet_edges(net.edges, g, sheet, inside, nullptr, 0);
  for (int j = 0; j < g.ny; ++j) {
    net.pinned[g.index(0, j)] = 1;
    net.pinned_value[g.index(0, j)] = 5.0;
    net.inflow[g.index(g.nx - 1, j)] = -2.0 / g.ny;
  }
  std::vector<double> v = solve_network(net);
  CHECK_NEAR(v[g.index(0, 0)], 5.0, 1e-12);
  CHECK_NEAR(v[g.index(g.nx - 1, 2)], 5.0 - 2.0 * 19.0 / 4.0, 1e-9);

  // cells cut off from the source drop out instead of breaking the solve
  Network cut(g.count());
  sheet[g.index(10, 0)] = sheet[g.index(10, 1)] = sheet[g.index(10, 2)] = sheet[g.index(10, 3)] = 0.0;
  add_sheet_edges(cut.edges, g, sheet, inside, nullptr, 0);
  cut.pinned[0] = 1;
  cut.pinned_value[0] = 1.0;
  keep_reachable(cut, {0});
  CHECK(cut.active[g.index(9, 3)]);
  CHECK(!cut.active[g.index(11, 0)]);
  std::vector<double> w = solve_network(cut);
  CHECK_NEAR(w[g.index(9, 3)], 1.0, 1e-9);
  CHECK(std::isnan(w[g.index(15, 2)]));
  return test_result();
}
