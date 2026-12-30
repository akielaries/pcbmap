#include "app/color_ramps.h"

#include <map>

const std::vector<QColor>& ramp_stops(const QString& name) {
  static const std::map<QString, std::vector<QColor>> ramps = {
      {"heat", {"#2a1508", "#7a2a12", "#c9401f", "#ec7a2c", "#f9b24b", "#fde0a0", "#fff8e7"}},
      {"cool", {"#0b2444", "#174f8a", "#2c78bd", "#5aa3d8", "#93c6ea", "#cfe6f7", "#f3faff"}},
      {"violet", {"#1d0b3a", "#47197d", "#7436b8", "#9d63d6", "#c197ea", "#e0c9f6", "#f7efff"}},
  };
  auto it = ramps.find(name);
  return it != ramps.end() ? it->second : ramps.at("heat");
}

std::vector<unsigned char> ramp_table(const QString& name) {
  const std::vector<QColor>& stops = ramp_stops(name);
  std::vector<unsigned char> out(256 * 3);
  for (int i = 0; i < 256; ++i) {
    float t = static_cast<float>(i) / 255.0f * static_cast<float>(stops.size() - 1);
    size_t a = static_cast<size_t>(t);
    size_t b = std::min(stops.size() - 1, a + 1);
    float f = t - static_cast<float>(a);
    out[i * 3 + 0] = static_cast<unsigned char>(stops[a].red() + (stops[b].red() - stops[a].red()) * f);
    out[i * 3 + 1] = static_cast<unsigned char>(stops[a].green() + (stops[b].green() - stops[a].green()) * f);
    out[i * 3 + 2] = static_cast<unsigned char>(stops[a].blue() + (stops[b].blue() - stops[a].blue()) * f);
  }
  return out;
}
