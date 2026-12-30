#include "solve/crosstalk.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <tuple>

#include "raster/copper_raster.h"
#include "solve/xt_gap.h"
#include "solve/xt_nets.h"

namespace pm {
namespace {

constexpr int kOversample = 4;

struct PairSum {
  double score = 0.0, length = 0.0;
  double gap = std::numeric_limits<double>::infinity();
};

IdImage draw_signal_tracks(const Board& board, const SignalGroups& groups, int layer, const Grid& px) {
  IdImage image(px);
  auto pen = [&](int net, double width_mm) {
    image.set_pen(groups.group_of_net[net], std::max(1.0f, static_cast<float>(std::round(width_mm / px.cell))));
  };
  for (const Track& t : board.tracks) {
    if (t.layer == layer && groups.group_of_net[t.net] > 0) {
      pen(t.net, t.width);
      draw_track(t, px, image);
    }
  }
  for (const ArcTrack& a : board.arcs) {
    if (a.layer == layer && groups.group_of_net[a.net] > 0) {
      pen(a.net, a.width);
      draw_arc(a, px, image);
    }
  }
  return image;
}

std::string short_name(const std::string& net) {
  size_t slash = net.rfind('/');
  return slash == std::string::npos ? net : net.substr(slash + 1);
}

}  // namespace

CrosstalkResult solve_crosstalk(const Board& board, const CrosstalkConfig& xt, const Grid& cells) {
  SignalGroups groups = group_signals(board, xt);
  CrosstalkResult out;
  out.pixels = cells.refined(kOversample);
  double fine = out.pixels.cell;
  int reach = static_cast<int>(xt.reach_mm / fine);
  const float nan = std::numeric_limits<float>::quiet_NaN();

  std::map<std::tuple<int, int, int>, PairSum> sums;  // victim, aggressor, layer
  for (int layer = 0; layer < static_cast<int>(board.copper_layers.size()); ++layer) {
    IdImage image = draw_signal_tracks(board, groups, layer, out.pixels);
    Neighbours near = nearest_other_track(image, reach);
    Field k(out.pixels.nx, out.pixels.ny, nan);
    for (size_t p = 0; p < k.v.size(); ++p) {
      int own = image.ids()[p];
      if (own == 0) {
        continue;
      }
      int other = near.other[p];
      if (other == 0) {
        k.v[p] = 0.0f;
        continue;
      }
      double gap = near.gap_px[p] * fine;
      double ratio = gap / xt.height_mm;
      // a neighbour only disturbs when it switches, hence the speed factor
      double coupling = groups.speed[other] / (1.0 + ratio * ratio);
      k.v[p] = static_cast<float>(coupling);
      // each pixel stands for (pixel / track width) of track length
      double length = fine / image.widths()[p];
      PairSum& s = sums[{own, other, layer}];
      s.score += coupling * length;
      s.length += length;
      s.gap = std::min(s.gap, gap);
    }
    out.coupling.push_back(std::move(k));
  }

  for (const auto& [key, s] : sums) {
    out.pairs.push_back({short_name(groups.names[std::get<0>(key)]), short_name(groups.names[std::get<1>(key)]),
                         std::get<2>(key), s.score, s.length, s.gap});
  }
  std::sort(out.pairs.begin(), out.pairs.end(),
            [](const CoupledPair& a, const CoupledPair& b) { return a.score > b.score; });
  // a pair shows up from both sides; keep the stronger view of each
  std::vector<CoupledPair> unique;
  std::set<std::tuple<std::string, std::string, int>> listed;
  for (CoupledPair& p : out.pairs) {
    if (listed.count({p.aggressor, p.victim, p.layer})) {
      continue;
    }
    listed.insert({p.victim, p.aggressor, p.layer});
    unique.push_back(std::move(p));
  }
  out.pairs = std::move(unique);
  return out;
}

}  // namespace pm
