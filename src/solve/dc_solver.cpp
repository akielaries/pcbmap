#include "solve/dc_solver.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "solve/dc_network.h"
#include "solve/linear_system.h"

namespace pm {
namespace {

struct BridgeCells {
  const Bridge* bridge;
  std::vector<int> a, b;
};

double mean_at(const std::vector<double>& v, const std::vector<int>& cells) {
  double sum = 0.0;
  for (int k : cells) {
    sum += v[k];
  }
  return sum / static_cast<double>(cells.size());
}

// current through every cell edge, shared half and half between the two cells it joins
void spread_flows(DcResult& out, const DcCopper& cu, const std::vector<Edge>& sheet_edges,
                  const std::vector<double>& volt) {
  const Grid& g = cu.cells;
  std::vector<double> jx(g.count(), 0.0), jy(g.count(), 0.0), heat(g.count(), 0.0);
  for (const Edge& e : sheet_edges) {
    if (std::isnan(volt[e.a]) || std::isnan(volt[e.b])) {
      continue;
    }
    double dv = volt[e.a] - volt[e.b];
    double amp = std::abs(e.g * dv);
    std::vector<double>& along = (e.b == e.a + 1) ? jx : jy;
    for (int k : {e.a, e.b}) {
      along[k] += amp / 2.0;
      heat[k] += e.g * dv * dv / 2.0;
    }
  }
  const float nan = std::numeric_limits<float>::quiet_NaN();
  out.density = Field(g.nx, g.ny, nan);
  out.heat = Field(g.nx, g.ny, 0.0f);
  for (int k = 0; k < g.count(); ++k) {
    if (std::isnan(volt[k])) {
      continue;
    }
    // amps divided by the copper width that sits in the cell
    double width_mm = std::max<double>(cu.fraction.v[k], 0.05) * g.cell;
    out.density.v[k] = static_cast<float>(std::hypot(jx[k], jy[k]) / width_mm);
    out.heat.v[k] = static_cast<float>(heat[k]);
    out.copper_heat_w += heat[k];
  }
}

}  // namespace

DcResult solve_dc(const Board& board, const Config& cfg, const Grid& cells, const Mask& inside) {
  const DcConfig& dc = *cfg.dc;
  auto stack = std::find_if(cfg.stack.begin(), cfg.stack.end(),
                            [&](const StackEntry& s) { return s.layer == dc.layer; });
  if (stack == cfg.stack.end()) {
    throw std::runtime_error("supply layer " + dc.layer + " is missing from the stack");
  }
  DcCopper cu = build_dc_copper(board, dc, stack->cu_um, cells);

  Network net(cells.count());
  add_sheet_edges(net.edges, cells, cu.sheet, inside, &cu.owner, 0);
  std::vector<Edge> sheet_edges = net.edges;

  std::vector<BridgeCells> bridges;
  for (const Bridge& br : dc.bridges) {
    BridgeCells bc{&br, {}, {}};
    bc.a = terminal_cells(board, cu, br.ref, cu.slot_of(board.net_index(br.net_a)), {});
    bc.b = terminal_cells(board, cu, br.ref, cu.slot_of(board.net_index(br.net_b)), {});
    if (bc.a.empty() || bc.b.empty()) {
      throw std::runtime_error("bridge " + br.ref + ": its pads are not on " + br.net_a + " and " + br.net_b);
    }
    // the part's conductance, split evenly over every pad pair
    double g = 1.0 / br.ohm / static_cast<double>(bc.a.size() * bc.b.size());
    for (int a : bc.a) {
      for (int b : bc.b) {
        net.edges.push_back({a, b, g});
      }
    }
    bridges.push_back(std::move(bc));
  }

  std::vector<int> source = terminal_cells(board, cu, dc.source.ref, -1, dc.source.pads);
  if (source.empty()) {
    throw std::runtime_error("source " + dc.source.ref + " has no pads on the supply nets");
  }
  for (int k : source) {
    net.pinned[k] = 1;
    net.pinned_value[k] = dc.volt;
  }
  // copper that never reaches the source carries nothing; leaving it out keeps the
  // maths solvable and the map honest
  keep_reachable(net, source);

  DcResult out;
  out.layer = board.layer_index(dc.layer);
  for (const Terminal& load : dc.loads) {
    std::vector<int> pads = terminal_cells(board, cu, load.ref, -1, load.pads);
    if (pads.empty()) {
      throw std::runtime_error("load " + load.ref + " has no pads on the supply nets");
    }
    for (int k : pads) {
      if (!net.active[k]) {
        throw std::runtime_error("load " + load.ref + " is not joined to the source by copper on " + dc.layer);
      }
      net.inflow[k] -= load.amp / static_cast<double>(pads.size());
    }
    out.total_amp += load.amp;
  }

  std::vector<double> volt = solve_network(net);

  out.volt = Field(cells.nx, cells.ny, std::numeric_limits<float>::quiet_NaN());
  for (int k = 0; k < cells.count(); ++k) {
    if (!std::isnan(volt[k])) {
      out.volt.v[k] = static_cast<float>(volt[k]);
      out.worst_drop_mv = std::max(out.worst_drop_mv, (dc.volt - volt[k]) * 1e3);
    }
  }
  spread_flows(out, cu, sheet_edges, volt);
  for (const BridgeCells& bc : bridges) {
    double dv = mean_at(volt, bc.a) - mean_at(volt, bc.b);
    out.lumped.push_back({bc.bridge->ref, dv / bc.bridge->ohm, dv * dv / bc.bridge->ohm});
  }
  return out;
}

}  // namespace pm
