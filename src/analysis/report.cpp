#include "analysis/analysis.h"

#include <cstdarg>
#include <cstdio>

namespace pm {
namespace {

void append(std::string& out, const char* format, ...) {
  char line[512];
  va_list args;
  va_start(args, format);
  std::vsnprintf(line, sizeof line, format, args);
  va_end(args);
  out += line;
}

}  // namespace

std::string format_report(const Analysis& a) {
  const Report& r = a.report;
  std::string out;
  append(out, "%s: %d x %d cells of %.2f mm, %zu layers; copper cover", a.name.c_str(), a.cells.nx, a.cells.ny,
         a.cells.cell, a.layers.size());
  for (size_t k = 0; k < a.layers.size(); ++k) {
    append(out, "%s %s %.0f%%", k ? "," : "", a.layers[k].c_str(), 100.0 * r.copper_cover[k]);
  }
  out += "\n";

  if (r.has_dc) {
    append(out, "dc: %.2f A from the source at %.1f V, copper heat %.0f mW, worst drop %.0f mV\n", r.dc_amp, r.supply_volt,
           1e3 * r.copper_heat_w, r.worst_drop_mv);
    for (const LumpedLoss& l : r.lumped) {
      append(out, "   %-5s %.2f A  %.0f mW\n", l.ref.c_str(), l.amp, 1e3 * l.watt);
    }
  }

  append(out, "heat in %.2f W, heat out through the faces %.2f W, hottest point %.1f C above ambient\n",
         r.heat_in_w, r.heat_out_w, r.peak_rise_c);
  for (const PartHeat& p : r.parts) {
    append(out, "   %-5s %-16.16s %5.2f W  board under it +%.1f C (%.0f C at %.0f C ambient)\n", p.ref.c_str(),
           p.value.c_str(), p.watt, p.rise_c, p.rise_c + r.ambient_c, r.ambient_c);
  }

  if (!r.pairs.empty()) {
    out += "crosstalk: strongest neighbours (score = mm run together, weighted by coupling):\n";
    for (size_t k = 0; k < r.pairs.size() && k < 12; ++k) {
      const CoupledPair& p = r.pairs[k];
      append(out, "   %-16s <-> %-16s %-6s score %5.1f  runs together %5.1f mm  gap %.2f mm\n", p.victim.c_str(),
             p.aggressor.c_str(), a.layers[p.layer].c_str(), p.score, p.length_mm, p.gap_mm);
    }
  }

  for (const std::string& w : a.warnings) {
    out += "warning: " + w + "\n";
  }
  for (const std::string& n : a.notes) {
    out += "note: " + n + "\n";
  }
  out += "time:";
  for (const auto& [stage, ms] : r.timings_ms) {
    append(out, " %s %.0f ms", stage.c_str(), ms);
  }
  out += "\n";
  return out;
}

}  // namespace pm
