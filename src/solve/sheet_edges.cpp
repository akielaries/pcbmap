#include "solve/sheet_edges.h"

namespace pm {

void add_sheet_edges(std::vector<Edge>& out, const Grid& g, const std::vector<double>& sheet,
                     const Mask& inside, const std::vector<int>* owner, int offset) {
  auto link = [&](int a, int b) {
    if (!inside[a] || !inside[b]) {
      return;
    }
    if (owner && (*owner)[a] != (*owner)[b]) {
      return;
    }
    double cond = series(sheet[a], sheet[b]);
    if (cond > 0.0) {
      out.push_back({a + offset, b + offset, cond});
    }
  };
  for (int j = 0; j < g.ny; ++j) {
    for (int i = 0; i < g.nx; ++i) {
      if (i + 1 < g.nx) {
        link(g.index(i, j), g.index(i + 1, j));
      }
      if (j + 1 < g.ny) {
        link(g.index(i, j), g.index(i, j + 1));
      }
    }
  }
}

}  // namespace pm
