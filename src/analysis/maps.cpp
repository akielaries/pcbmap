#include "analysis/maps.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace pm {
namespace {

const float kNone = std::numeric_limits<float>::quiet_NaN();

double largest(const Field& f) {
  double best = 0.0;
  for (float x : f.v) {
    if (!std::isnan(x)) {
      best = std::max<double>(best, x);
    }
  }
  return best;
}

// the supply maps live on one layer; the others stay dark
std::vector<Field> only_on(const Field& f, int layer, int layer_count) {
  std::vector<Field> out(layer_count, Field(f.nx, f.ny, kNone));
  out[layer] = f;
  return out;
}

}  // namespace

Map heat_map(const HeatResult& heat) {
  Map m;
  m.id = "heat";
  m.label = "Heat";
  m.unit = "C above ambient";
  m.note = "How much warmer than the surrounding air each layer runs. Heat starts under the parts, "
           "spreads sideways through copper and leaves through both faces.";
  m.ramp = "heat";
  m.max = std::max(heat.peak_c, 0.1);
  m.layers = heat.rise;
  return m;
}

Map current_map(const DcResult& dc, int layer_count) {
  Field j = dc.density;
  for (float& x : j.v) {
    if (!(x > 1e-3f)) {
      x = kNone;  // copper that carries next to nothing would only add clutter
    }
  }
  Map m;
  m.id = "current";
  m.label = "Current";
  m.unit = "A per mm of copper width";
  m.note = "How hard the supply copper works: amps squeezed through each millimetre of copper width. "
           "Narrow necks glow.";
  m.ramp = "heat";
  m.min = 0.01;
  m.max = std::max(largest(j), 0.02);
  m.log = true;
  m.sparse = true;
  m.layers = only_on(j, dc.layer, layer_count);
  return m;
}

Map drop_map(const DcResult& dc, double supply_volt, int layer_count) {
  Field drop = dc.volt;
  for (float& x : drop.v) {
    x = static_cast<float>((supply_volt - x) * 1e3);
  }
  Map m;
  m.id = "drop";
  m.label = "Voltage drop";
  m.unit = "mV lost from the input";
  m.note = "Voltage already lost in copper, fuse and shunts by the time the supply reaches each point.";
  m.ramp = "cool";
  m.max = std::max(dc.worst_drop_mv, 1.0);
  m.sparse = true;
  m.layers = only_on(drop, dc.layer, layer_count);
  return m;
}

Map crosstalk_map(const CrosstalkResult& xt, int shrink_by) {
  Map m;
  m.id = "xtalk";
  m.label = "Crosstalk";
  m.unit = "coupling to the nearest other signal, scaled by its speed (0 to 1)";
  m.note = "Crosstalk is one signal leaking into its neighbour. Tracks glow where a fast-switching signal "
           "runs close beside them compared with their height over the ground plane. Slow and static "
           "neighbours are dimmed.";
  m.ramp = "violet";
  m.sparse = true;
  for (const Field& f : xt.coupling) {
    m.layers.push_back(shrink_by > 1 ? shrink_max(f, shrink_by) : f);
  }
  return m;
}

}  // namespace pm
