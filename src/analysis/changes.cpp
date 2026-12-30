#include "analysis/changes.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <limits>

namespace pm {
namespace {

std::string text(const char* format, ...) {
  char buf[256];
  va_list args;
  va_start(args, format);
  std::vsnprintf(buf, sizeof buf, format, args);
  va_end(args);
  return buf;
}

void count_line(std::vector<std::string>& out, const char* what, int before, int after) {
  if (after != before) {
    out.push_back(text("%s: %+d (now %d)", what, after - before, after));
  }
}

const Map* find_map(const Analysis& a, const char* id) {
  for (const Map& m : a.maps) {
    if (m.id == id) {
      return &m;
    }
  }
  return nullptr;
}

/// the chip or connector closest to a point, to give a spot on the board a name
std::string nearest_part(const Analysis& a, double x, double y) {
  const PartRow* best = nullptr;
  double best_d2 = std::numeric_limits<double>::max();
  for (const PartRow& part : a.part_rows) {
    double d2 = (part.x - x) * (part.x - x) + (part.y - y) * (part.y - y);
    if (part.pads >= 3 && d2 < best_d2) {
      best = &part;
      best_d2 = d2;
    }
  }
  return best ? best->ref : "?";
}

/// where the heat map moved most between the two runs
void heat_spot(std::vector<std::string>& out, const Analysis& before, const Analysis& after) {
  const Map* was = find_map(before, "heat");
  const Map* now = find_map(after, "heat");
  if (!was || !now || was->layers.size() != now->layers.size() || before.cells.nx != after.cells.nx ||
      before.cells.ny != after.cells.ny) {
    return;
  }
  double worst = 0.0;
  int at = -1, layer = 0;
  for (size_t k = 0; k < now->layers.size(); ++k) {
    for (size_t c = 0; c < now->layers[k].v.size(); ++c) {
      double d = now->layers[k].v[c] - was->layers[k].v[c];
      if (!std::isnan(d) && std::abs(d) > std::abs(worst)) {
        worst = d;
        at = static_cast<int>(c);
        layer = static_cast<int>(k);
      }
    }
  }
  if (at < 0 || std::abs(worst) < 0.1) {
    return;
  }
  double x = after.cells.center_x(at % after.cells.nx), y = after.cells.center_y(at / after.cells.nx);
  out.push_back(text("biggest local change: %+.1f C on %s near %s (at %.1f, %.1f mm)", worst,
                     after.layers[layer].c_str(), nearest_part(after, x, y).c_str(), x, y));
}

void part_lines(std::vector<std::string>& out, const Analysis& before, const Analysis& after) {
  std::vector<std::pair<double, std::string>> moved;
  for (const PartHeat& now : after.report.parts) {
    for (const PartHeat& was : before.report.parts) {
      double d = now.rise_c - was.rise_c;
      if (was.ref == now.ref && std::abs(d) >= 0.1) {
        moved.emplace_back(std::abs(d), text("%s %s by %.1f C (%+.1f to %+.1f C)", now.ref.c_str(),
                                             d < 0 ? "cooler" : "warmer", std::abs(d), was.rise_c, now.rise_c));
      }
    }
  }
  std::sort(moved.rbegin(), moved.rend());
  for (size_t k = 0; k < moved.size() && k < 6; ++k) {
    out.push_back(moved[k].second);
  }
  if (moved.size() > 6) {
    out.push_back(text("and %zu more parts by less", moved.size() - 6));
  }
}

}  // namespace

std::vector<std::string> describe_changes(const Analysis& before, const Analysis& after) {
  std::vector<std::string> out;
  const BoardCounts& b = before.counts;
  const BoardCounts& a = after.counts;
  count_line(out, "vias", b.vias, a.vias);
  count_line(out, "track segments", b.tracks, a.tracks);
  count_line(out, "zone fills", b.fills, a.fills);
  count_line(out, "parts", b.parts, a.parts);
  for (size_t k = 0; k < after.layers.size() && k < before.report.copper_cover.size(); ++k) {
    double d = 100.0 * (after.report.copper_cover[k] - before.report.copper_cover[k]);
    if (std::abs(d) >= 0.1) {
      out.push_back(text("copper on %s: %+.1f%% (now %.0f%%)", after.layers[k].c_str(), d,
                         100.0 * after.report.copper_cover[k]));
    }
  }

  const Report& rb = before.report;
  const Report& ra = after.report;
  if (std::abs(ra.heat_in_w - rb.heat_in_w) >= 0.005) {
    out.push_back(text("heat: %.2f W to %.2f W", rb.heat_in_w, ra.heat_in_w));
  }
  if (std::abs(ra.peak_rise_c - rb.peak_rise_c) >= 0.1) {
    out.push_back(text("hottest point: %+.1f C to %+.1f C (%+.1f)", rb.peak_rise_c, ra.peak_rise_c,
                       ra.peak_rise_c - rb.peak_rise_c));
  }
  part_lines(out, before, after);
  heat_spot(out, before, after);

  if (rb.has_dc != ra.has_dc) {
    out.push_back(ra.has_dc ? "supply maps appeared" : "supply maps are gone");
  } else if (ra.has_dc) {
    if (std::abs(ra.supply_volt - rb.supply_volt) >= 0.05) {
      out.push_back(text("supply voltage: %.1f V to %.1f V", rb.supply_volt, ra.supply_volt));
    }
    if (std::abs(ra.dc_amp - rb.dc_amp) >= 0.005) {
      out.push_back(text("supply current: %.2f A to %.2f A", rb.dc_amp, ra.dc_amp));
    }
    if (std::abs(ra.worst_drop_mv - rb.worst_drop_mv) >= 1.0) {
      out.push_back(text("worst voltage drop: %.0f mV to %.0f mV", rb.worst_drop_mv, ra.worst_drop_mv));
    }
    if (std::abs(ra.copper_heat_w - rb.copper_heat_w) >= 0.005) {
      out.push_back(text("lost in copper: %.2f W to %.2f W", rb.copper_heat_w, ra.copper_heat_w));
    }
  }
  return out;
}

}  // namespace pm
