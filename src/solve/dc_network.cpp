#include "solve/dc_network.h"

#include <algorithm>
#include <stdexcept>
#include <unordered_set>

#include "raster/copper_raster.h"

namespace pm {
namespace {

constexpr double kRhoCu = 1.72e-8;  // ohm m
constexpr int kOversample = 4;

}  // namespace

DcCopper build_dc_copper(const Board& board, const DcConfig& dc, double cu_um, const Grid& cells) {
  int layer = board.layer_index(dc.layer);
  if (layer < 0) {
    throw std::runtime_error("supply layer " + dc.layer + " is not a copper layer of this board");
  }
  DcCopper out;
  out.cells = cells;
  out.fraction = Field(cells.nx, cells.ny);
  out.owner.assign(cells.count(), -1);

  // one picture per net, so two nets that share a cell are never joined by accident;
  // the cell goes to whichever net covers more of it
  for (size_t slot = 0; slot < dc.nets.size(); ++slot) {
    int net = board.net_index(dc.nets[slot]);
    out.net_ids.push_back(net);
    if (net < 0) {
      continue;
    }
    std::unordered_set<int> only{net};
    Field f = copper_fraction(board, {layer, &only}, cells, kOversample);
    for (int k = 0; k < cells.count(); ++k) {
      if (f.v[k] > out.fraction.v[k]) {
        out.fraction.v[k] = f.v[k];
        out.owner[k] = static_cast<int>(slot);
      }
    }
  }

  double thickness = cu_um * 1e-6;
  out.sheet.assign(cells.count(), 0.0);
  for (int k = 0; k < cells.count(); ++k) {
    // slivers under 2 percent of a cell are raster noise, not a current path
    if (out.fraction.v[k] > 0.02f) {
      out.sheet[k] = out.fraction.v[k] * thickness / kRhoCu;
    }
  }
  return out;
}

int DcCopper::slot_of(int board_net) const {
  auto it = std::find(net_ids.begin(), net_ids.end(), board_net);
  return it == net_ids.end() || board_net < 0 ? -1 : static_cast<int>(it - net_ids.begin());
}

int DcCopper::nearest_copper(Vec2 at, int net_slot, const std::string& what) const {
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
      if (sheet[k] > 0.0 && owner[k] == net_slot && d2 < best_d2) {
        best = k;
        best_d2 = d2;
      }
    }
  }
  if (best < 0) {
    throw std::runtime_error(what + ": no supply copper under its pad");
  }
  return best;
}

std::vector<int> terminal_cells(const Board& board, const DcCopper& copper, const std::string& ref,
                                int net_filter, const std::vector<std::string>& numbers) {
  const Footprint* fp = board.find_footprint(ref);
  if (!fp) {
    throw std::runtime_error("no footprint " + ref + " on the board");
  }
  std::vector<int> out;
  for (const Pad& pad : fp->pads) {
    int slot = copper.slot_of(pad.net);
    if (slot < 0 || (net_filter >= 0 && slot != net_filter)) {
      continue;
    }
    if (!numbers.empty() && std::find(numbers.begin(), numbers.end(), pad.number) == numbers.end()) {
      continue;
    }
    out.push_back(copper.nearest_copper(pad.at, slot, ref + " pad " + pad.number));
  }
  return out;
}

}  // namespace pm
