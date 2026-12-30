#include "config/auto_config.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace pm {
namespace {

/// the distinct nets a part's pads sit on, ground and unconnected pads left out
std::set<int> live_nets(const Board& board, const Footprint& part) {
  std::set<int> nets;
  for (const Pad& pad : part.pads) {
    if (pad.net > 0 && !looks_like_ground(board.nets[pad.net])) {
      nets.insert(pad.net);
    }
  }
  return nets;
}

/// resistance of a part that could sit in the supply path: its Ohm field, or for
/// resistors a value that reads as a shunt (well under an ohm)
std::optional<double> series_ohm(const Footprint& part) {
  if (auto ohm = field_number(part, kFieldOhm)) {
    return ohm;
  }
  if (!part.ref.empty() && part.ref.front() == 'R') {
    auto value = parse_quantity(part.value);
    if (value && *value > 0.0 && *value <= 1.0) {
      return value;
    }
  }
  return std::nullopt;
}

/// the two nets a series part joins: `known` is the supply net it was reached from.
/// a fuse has exactly two. a pass transistor or a four-terminal shunt has more (gate,
/// sense lines), and there the other end is the remaining net that is named like a rail
std::optional<int> other_end(const Board& board, const Footprint& part, const std::set<int>& known) {
  std::set<int> nets = live_nets(board, part);
  int reached = 0;
  std::vector<int> rest;
  for (int net : nets) {
    if (known.count(net)) {
      ++reached;
    } else if (nets.size() == 2 || looks_like_rail(board.nets[net])) {
      rest.push_back(net);
    }
  }
  if (reached != 1 || rest.empty()) {
    return std::nullopt;
  }
  auto pads_on = [&](int net) {
    return std::count_if(part.pads.begin(), part.pads.end(), [&](const Pad& p) { return p.net == net; });
  };
  return *std::max_element(rest.begin(), rest.end(), [&](int a, int b) { return pads_on(a) < pads_on(b); });
}

}  // namespace

void derive_supply(Config& cfg, const Board& board, std::vector<std::string>& notes) {
  const Footprint* source = nullptr;
  std::pair<double, double> volt{0.0, 0.0};
  for (const Footprint& part : board.footprints) {
    if (auto v = parse_range(field_text(part, kFieldSupply))) {
      if (source) {
        notes.push_back("More than one part has a " + std::string(kFieldSupply) + " field; using " + source->ref +
                        " and ignoring " + part.ref + ".");
        continue;
      }
      source = &part;
      volt = *v;
    }
  }
  if (!source) {
    notes.push_back("No supply maps yet: put a " + std::string(kFieldSupply) + " field (volts) on the part the "
                    "supply enters through, and " + std::string(kFieldLoad) + " (amps) on the parts that draw from it.");
    return;
  }

  // start at the source and follow fuses and shunts outward to find every supply net
  std::set<int> nets = live_nets(board, *source);
  DcConfig dc;
  std::set<std::string> used;
  for (bool grew = true; grew;) {
    grew = false;
    for (const Footprint& part : board.footprints) {
      if (used.count(part.ref) || part.ref == source->ref) {
        continue;
      }
      auto far = other_end(board, part, nets);
      if (!far) {
        continue;
      }
      int b = *far, a = 0;
      for (int net : live_nets(board, part)) {
        if (nets.count(net)) {
          a = net;
        }
      }
      auto ohm = series_ohm(part);
      if (!ohm) {
        if (part.ref.front() == 'F') {
          notes.push_back(part.ref + " looks like a fuse in the supply path but has no " + std::string(kFieldOhm) +
                          " field, so the supply map stops there.");
          used.insert(part.ref);
        }
        continue;
      }
      dc.bridges.push_back({part.ref, board.nets[a], board.nets[b], *ohm});
      cfg.dc_heat_parts.push_back(part.ref);
      nets.insert(b);
      used.insert(part.ref);
      grew = true;
    }
  }

  for (const Footprint& part : board.footprints) {
    auto amp = field_number(part, kFieldLoad);
    if (!amp) {
      continue;
    }
    std::set<int> ends = live_nets(board, part);
    bool on_supply = std::any_of(ends.begin(), ends.end(), [&](int n) { return nets.count(n) > 0; });
    if (on_supply) {
      // "7.2W" is a constant-power load, turned into amps once the voltage is chosen
      bool watts = in_watts(field_text(part, kFieldLoad));
      dc.loads.push_back({part.ref, part.value.empty() ? part.ref : part.value, {}, watts ? 0.0 : *amp,
                          watts ? *amp : 0.0});
    } else {
      notes.push_back(part.ref + " has a " + std::string(kFieldLoad) + " field but none of its pads is on the supply.");
    }
  }
  if (dc.loads.empty()) {
    notes.push_back("No supply maps yet: no part has a " + std::string(kFieldLoad) + " field (amps), so no current flows.");
    return;
  }

  dc.volt = dc.volt_min = volt.first;
  dc.volt_max = volt.second;
  dc.source.ref = source->ref;
  dc.source.name = source->ref;
  for (int n : nets) {
    dc.nets.push_back(board.nets[n]);
  }
  cfg.dc = std::move(dc);
}

}  // namespace pm
