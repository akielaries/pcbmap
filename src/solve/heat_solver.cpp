#include "solve/heat_solver.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "raster/board_fields.h"
#include "solve/linear_system.h"

namespace pm {
namespace {

constexpr double kCu = 390.0;     // W/m/K
constexpr double kFr4Xy = 0.8;    // along the glass weave
constexpr double kFr4Z = 0.3;     // through it

struct Patch {
  int i0, j0, i1, j1;
};

Patch patch_of(const Grid& g, const Box& box) {
  return {g.col(box.x0), g.row(box.y0), g.col(box.x1), g.row(box.y1)};
}

// blocks of 4 x 4 cells per layer, numbered without gaps; the solver uses them to move
// heat across the board quickly
std::vector<int> coarse_groups(const Grid& g, const Mask& inside, int layers) {
  constexpr int block = 4;
  int bx = (g.nx + block - 1) / block, by = (g.ny + block - 1) / block;
  std::vector<int> number(static_cast<size_t>(bx) * by, -1);
  std::vector<int> group(static_cast<size_t>(g.count()) * layers, 0);
  int used = 0;
  for (int j = 0; j < g.ny; ++j) {
    for (int i = 0; i < g.nx; ++i) {
      if (inside[g.index(i, j)]) {
        int& n = number[static_cast<size_t>(j / block) * bx + i / block];
        if (n < 0) {
          n = used++;
        }
      }
    }
  }
  for (int k = 0; k < layers; ++k) {
    for (int j = 0; j < g.ny; ++j) {
      for (int i = 0; i < g.nx; ++i) {
        int n = number[static_cast<size_t>(j / block) * bx + i / block];
        group[static_cast<size_t>(k) * g.count() + g.index(i, j)] = std::max(n, 0) + k * used;
      }
    }
  }
  return group;
}

}  // namespace

HeatResult solve_heat(const Board& board, const Config& cfg, const Grid& g, const Mask& inside,
                      const HeatInput& input) {
  int layers = static_cast<int>(cfg.stack.size());
  int per_layer = g.count();
  double area = g.cell * 1e-3 * g.cell * 1e-3;
  Network net(per_layer * layers);
  HeatResult out;

  for (int k = 0; k < layers; ++k) {
    const StackEntry& s = cfg.stack[k];
    // copper and its share of laminate conduct side by side
    std::vector<double> sheet(per_layer);
    for (int c = 0; c < per_layer; ++c) {
      sheet[c] = input.copper[k].v[c] * kCu * s.cu_um * 1e-6 + kFr4Xy * s.slab_mm * 1e-3;
    }
    add_sheet_edges(net.edges, g, sheet, inside, nullptr, k * per_layer);
  }

  Field barrels = barrel_area(board, g, cfg.plating_um);
  for (int k = 0; k + 1 < layers; ++k) {
    double d = cfg.stack[k].below_mm * 1e-3;
    for (int c = 0; c < per_layer; ++c) {
      if (inside[c]) {
        double cond = (kFr4Z * area + kCu * barrels.v[c]) / d;
        net.edges.push_back({k * per_layer + c, (k + 1) * per_layer + c, cond});
      }
    }
  }

  int last = (layers - 1) * per_layer;
  for (int c = 0; c < per_layer; ++c) {
    for (int k = 0; k < layers; ++k) {
      net.active[k * per_layer + c] = inside[c];
    }
    net.to_ground[c] += cfg.air.h_top * area;
    net.to_ground[last + c] += cfg.air.h_bottom * area;
  }

  struct Placed {
    PartHeat part;
    Patch patch;
    int layer;
  };
  std::vector<Placed> placed;
  for (const auto& [ref, watt] : input.parts) {
    const Footprint* fp = board.find_footprint(ref);
    if (!fp) {
      out.warnings.push_back("no footprint " + ref + " on the board; its heat is left out");
      continue;
    }
    // a part is a flat patch of heat the size of its courtyard, on its own side
    Patch p = patch_of(g, fp->courtyard);
    int layer = fp->flipped ? layers - 1 : 0;
    int cells = 0;
    for (int j = p.j0; j <= p.j1; ++j) {
      for (int i = p.i0; i <= p.i1; ++i) {
        cells += inside[g.index(i, j)];
      }
    }
    for (int j = p.j0; j <= p.j1 && cells > 0; ++j) {
      for (int i = p.i0; i <= p.i1; ++i) {
        if (inside[g.index(i, j)]) {
          net.inflow[layer * per_layer + g.index(i, j)] += watt / cells;
        }
      }
    }
    Vec2 centre{g.x0 + (p.i0 + p.i1 + 1) / 2.0 * g.cell, g.y0 + (p.j0 + p.j1 + 1) / 2.0 * g.cell};
    placed.push_back({{ref, fp->value, watt, 0.0, centre}, p, layer});
  }
  for (const auto& [layer, watts] : input.extra) {
    for (int c = 0; c < per_layer; ++c) {
      if (inside[c] && !std::isnan(watts->v[c])) {
        net.inflow[layer * per_layer + c] += watts->v[c];
      }
    }
  }
  for (int n = 0; n < net.nodes(); ++n) {
    out.heat_in_w += net.active[n] ? net.inflow[n] : 0.0;
  }

  net.coarse_group = coarse_groups(g, inside, layers);
  std::vector<double> rise = solve_network(net);

  for (int k = 0; k < layers; ++k) {
    Field f(g.nx, g.ny, std::numeric_limits<float>::quiet_NaN());
    for (int c = 0; c < per_layer; ++c) {
      double t = rise[k * per_layer + c];
      if (!std::isnan(t)) {
        f.v[c] = static_cast<float>(t);
        out.peak_c = std::max(out.peak_c, t);
        out.heat_out_w += net.to_ground[k * per_layer + c] * t;
      }
    }
    out.rise.push_back(std::move(f));
  }
  for (Placed& p : placed) {
    for (int j = p.patch.j0; j <= p.patch.j1; ++j) {
      for (int i = p.patch.i0; i <= p.patch.i1; ++i) {
        float t = out.rise[p.layer].at(i, j);
        if (!std::isnan(t)) {
          p.part.rise_c = std::max<double>(p.part.rise_c, t);
        }
      }
    }
    out.parts.push_back(std::move(p.part));
  }
  std::sort(out.parts.begin(), out.parts.end(),
            [](const PartHeat& a, const PartHeat& b) { return a.rise_c > b.rise_c; });
  return out;
}

}  // namespace pm
