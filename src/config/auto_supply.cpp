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

/// the copper layer that carries most of the supply nets' copper
int busiest_layer(const Board& board, const std::set<int>& nets) {
  std::vector<double> area(board.copper_layers.size(), 0.0);
  for (const Track& t : board.tracks) {
    if (nets.count(t.net)) {
      area[t.layer] += std::hypot(t.b.x - t.a.x, t.b.y - t.a.y) * t.width;
    }
  }
  for (const ZoneFill& fill : board.fills) {
    if (!nets.count(fill.net)) {
      continue;
    }
    double twice = 0.0;
    for (size_t k = 0; k < fill.pts.size(); ++k) {
      Vec2 p = fill.pts[k], q = fill.pts[(k + 1) % fill.pts.size()];
      twice += p.x * q.y - q.x * p.y;
    }
    area[fill.layer] += std::abs(twice) / 2.0;
  }
  return static_cast<int>(std::max_element(area.begin(), area.end()) - area.begin());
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
      std::set<int> ends = live_nets(board, part);
      if (ends.size() != 2 || used.count(part.ref)) {
        continue;
      }
      int a = *ends.begin(), b = *ends.rbegin();
      if (nets.count(a) == nets.count(b)) {
        continue;  // not on the supply at all, or both ends already known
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
      if (!nets.count(a)) {
        std::swap(a, b);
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
  dc.layer = board.copper_layers[busiest_layer(board, nets)];
  cfg.dc = std::move(dc);
}

}  // namespace pm
