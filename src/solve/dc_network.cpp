#include "solve/dc_network.h"

#include <algorithm>
#include <numbers>
#include <stdexcept>
#include <unordered_set>

#include "raster/copper_raster.h"

namespace pm {
namespace {

constexpr double kRhoCu = 1.72e-8;  // ohm m
constexpr int kOversample = 4;

/// which supply nets have anything at all on a layer, so empty ones cost nothing
std::vector<uint8_t> nets_on_layer(const Board& board, int layer, const std::vector<int>& net_ids) {
  std::vector<uint8_t> present(net_ids.size(), 0);
  auto mark = [&](int net) {
    auto it = std::find(net_ids.begin(), net_ids.end(), net);
    if (it != net_ids.end()) {
      present[it - net_ids.begin()] = 1;
    }
  };
  for (const Track& t : board.tracks) {
    if (t.layer == layer) {
      mark(t.net);
    }
  }
  for (const ArcTrack& a : board.arcs) {
    if (a.layer == layer) {
      mark(a.net);
    }
  }
  for (const ZoneFill& f : board.fills) {
    if (f.layer == layer) {
      mark(f.net);
    }
  }
  for (const Via& v : board.vias) {
    if (layer >= v.top && layer <= v.bottom) {
      mark(v.net);
    }
  }
  for (const Footprint& fp : board.footprints) {
    for (const Pad& pad : fp.pads) {
      if (pad.on_layer(layer)) {
        mark(pad.net);
      }
    }
  }
  return present;
}

DcCopper layer_copper(const Board& board, int layer, const std::vector<int>& net_ids, double cu_um,
                      const Grid& cells) {
  DcCopper out;
  out.fraction = Field(cells.nx, cells.ny);
  out.owner.assign(cells.count(), -1);
  out.sheet.assign(cells.count(), 0.0);
  std::vector<uint8_t> present = nets_on_layer(board, layer, net_ids);

  // one picture per net, so two nets that share a cell are never joined by accident;
  // the cell goes to whichever net covers more of it
  for (size_t slot = 0; slot < net_ids.size(); ++slot) {
    if (net_ids[slot] < 0 || !present[slot]) {
      continue;
    }
    std::unordered_set<int> only{net_ids[slot]};
    Field f = copper_fraction(board, {layer, &only}, cells, kOversample);
    for (int k = 0; k < cells.count(); ++k) {
      if (f.v[k] > out.fraction.v[k]) {
        out.fraction.v[k] = f.v[k];
        out.owner[k] = static_cast<int>(slot);
      }
    }
    out.used = true;
  }
  double thickness = cu_um * 1e-6;
  for (int k = 0; k < cells.count(); ++k) {
    // slivers under 2 percent of a cell are raster noise, not a current path
    if (out.fraction.v[k] > 0.02f) {
      out.sheet[k] = out.fraction.v[k] * thickness / kRhoCu;
    }
  }
  return out;
}

}  // namespace

DcStack build_dc_stack(const Board& board, const Config& cfg, const Grid& cells) {
  const DcConfig& dc = *cfg.dc;
  int only = dc.layer.empty() ? -1 : board.layer_index(dc.layer);
  if (!dc.layer.empty() && only < 0) {
    throw std::runtime_error("supply layer " + dc.layer + " is not a copper layer of this board");
  }
  DcStack out;
  out.cells = cells;
  for (const std::string& name : dc.nets) {
    out.net_ids.push_back(board.net_index(name));
  }
  for (int layer = 0; layer < static_cast<int>(board.copper_layers.size()); ++layer) {
    if (only >= 0 && layer != only) {
      out.layers.emplace_back();
      continue;
    }
    out.layers.push_back(layer_copper(board, layer, out.net_ids, cfg.stack[layer].cu_um, cells));
  }
  return out;
}

int DcStack::slot_of(int board_net) const {
  auto it = std::find(net_ids.begin(), net_ids.end(), board_net);
  return it == net_ids.end() || board_net < 0 ? -1 : static_cast<int>(it - net_ids.begin());
}

int DcStack::nearest_copper(int layer, Vec2 at, int net_slot) const {
  const DcCopper& cu = layers[layer];
  if (!cu.used) {
    return -1;
  }
  int ci = cells.col(at.x), cj = cells.row(at.y);
  int best = -1, best_d2 = 1 << 30;
  for (int dj = -6; dj <= 6; ++dj) {
    for (int di = -6; di <= 6; ++di) {
      int i = ci + di, j = cj + dj;
      if (i < 0 || j < 0 || i >= cells.nx || j >= cells.ny) {
        continue;
      }
      int k = cells.index(i, j);
      int d2 = di * di + dj * dj;
      if (cu.sheet[k] > 0.0 && cu.owner[k] == net_slot && d2 < best_d2) {
        best = k;
        best_d2 = d2;
      }
    }
  }
  return best;
}

void add_barrels(std::vector<Edge>& out, const Board& board, const Config& cfg, const DcStack& stack) {
  double wall = cfg.plating_um * 1e-6;
  int layer_count = static_cast<int>(stack.layers.size());
  // a barrel joins the layers it finds its own net's copper on, one stretch at a time
  auto add = [&](Vec2 at, double drill_mm, int net, int top, int bottom) {
    int slot = stack.slot_of(net);
    if (slot < 0 || drill_mm <= 0.0) {
      return;
    }
    double area = std::numbers::pi * drill_mm * 1e-3 * wall;
    int last_layer = -1, last_cell = -1;
    double length_mm = 0.0;
    for (int layer = std::max(top, 0); layer <= std::min(bottom, layer_count - 1); ++layer) {
      int cell = stack.nearest_copper(layer, at, slot);
      // only copper right at the hole counts; further away it is some other feature
      bool here = cell >= 0 && std::abs(stack.cells.col(at.x) - cell % stack.cells.nx) <= 1 &&
                  std::abs(stack.cells.row(at.y) - cell / stack.cells.nx) <= 1;
      if (here && last_layer >= 0 && length_mm > 0.0) {
        out.push_back({stack.node(last_layer, last_cell), stack.node(layer, cell),
                       area / (kRhoCu * length_mm * 1e-3)});
      }
      if (here) {
        last_layer = layer;
        last_cell = cell;
        length_mm = 0.0;
      }
      length_mm += cfg.stack[layer].below_mm;
    }
  };
  for (const Via& v : board.vias) {
    add(v.at, v.drill, v.net, v.top, v.bottom);
  }
  for (const Footprint& fp : board.footprints) {
    for (const Pad& pad : fp.pads) {
      if (pad.kind == PadKind::thru_hole) {
        add(pad.at, pad.drill, pad.net, 0, layer_count - 1);
      }
    }
  }
}

std::vector<int> terminal_nodes(const Board& board, const DcStack& stack, const std::string& ref,
                                int net_filter, const std::vector<std::string>& numbers) {
  const Footprint* fp = board.find_footprint(ref);
  if (!fp) {
    throw std::runtime_error("no footprint " + ref + " on the board");
  }
  std::vector<int> out;
  for (const Pad& pad : fp->pads) {
    int slot = stack.slot_of(pad.net);
    if (slot < 0 || (net_filter >= 0 && slot != net_filter)) {
      continue;
    }
    if (!numbers.empty() && std::find(numbers.begin(), numbers.end(), pad.number) == numbers.end()) {
      continue;
    }
    bool found = false;
    for (int layer = 0; layer < static_cast<int>(stack.layers.size()); ++layer) {
      int cell = pad.on_layer(layer) ? stack.nearest_copper(layer, pad.at, slot) : -1;
      if (cell >= 0) {
        out.push_back(stack.node(layer, cell));
        found = true;
      }
    }
    if (!found) {
      throw std::runtime_error(ref + " pad " + pad.number + ": no supply copper under its pad");
    }
  }
  return out;
}

}  // namespace pm
