#include "solve/xt_nets.h"

#include <algorithm>
#include <map>
#include <regex>
#include <set>

namespace pm {
namespace {

std::string pair_base(const std::string& name, const std::set<std::string>& all) {
  if (name.empty() || (name.back() != 'P' && name.back() != 'N')) {
    return name;
  }
  std::string partner = name;
  partner.back() = name.back() == 'P' ? 'N' : 'P';
  if (!all.count(partner)) {
    return name;
  }
  return name.substr(0, name.size() - 1) + "(pair)";
}

}  // namespace

SignalGroups group_signals(const Board& board, const CrosstalkConfig& xt) {
  std::regex skip(xt.skip);
  // only nets that actually have copper routed count
  std::vector<uint8_t> routed(board.nets.size(), 0);
  for (const Track& t : board.tracks) {
    routed[t.net] = 1;
  }
  for (const ArcTrack& a : board.arcs) {
    routed[a.net] = 1;
  }
  for (const Via& v : board.vias) {
    routed[v.net] = 1;
  }
  std::set<std::string> signals;
  for (size_t n = 1; n < board.nets.size(); ++n) {
    if (routed[n] && !board.nets[n].empty() && !std::regex_search(board.nets[n], skip)) {
      signals.insert(board.nets[n]);
    }
  }

  std::map<std::string, int> group_id;
  for (const std::string& name : signals) {
    group_id.emplace(pair_base(name, signals), 0);
  }
  SignalGroups out;
  out.names.push_back("");
  for (auto& [name, id] : group_id) {
    id = static_cast<int>(out.names.size());
    out.names.push_back(name);
  }
  out.group_of_net.assign(board.nets.size(), 0);
  for (size_t n = 1; n < board.nets.size(); ++n) {
    if (signals.count(board.nets[n])) {
      out.group_of_net[n] = group_id[pair_base(board.nets[n], signals)];
    }
  }

  // first matching class wins; nets nobody classified are treated as fast, the safe side
  std::vector<std::regex> patterns;
  for (const SpeedClass& s : xt.speed) {
    patterns.emplace_back(s.pattern);
  }
  out.speed.assign(out.names.size(), 1.0f);
  for (size_t g = 1; g < out.names.size(); ++g) {
    for (size_t k = 0; k < patterns.size(); ++k) {
      if (std::regex_search(out.names[g], patterns[k])) {
        out.speed[g] = static_cast<float>(xt.speed[k].factor);
        break;
      }
    }
  }
  return out;
}

}  // namespace pm
