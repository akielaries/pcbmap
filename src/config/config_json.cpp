#include "config/auto_config.h"

#include <nlohmann/json.hpp>

namespace pm {

std::string config_to_json(const Config& cfg) {
  using Json = nlohmann::ordered_json;
  Json j;
  j["name"] = cfg.name;
  j["board"] = cfg.board_path;
  j["cell_mm"] = cfg.cell_mm;
  j["plating_um"] = cfg.plating_um;
  for (const StackEntry& s : cfg.stack) {
    j["stack"][s.layer] = {{"cu_um", s.cu_um}, {"slab_mm", s.slab_mm}, {"below_mm", s.below_mm}};
  }
  j["air"] = {{"ambient_c", cfg.air.ambient_c}, {"h_top", cfg.air.h_top}, {"h_bottom", cfg.air.h_bottom}};
  j["parts"] = Json::object();
  for (const auto& [ref, watt] : cfg.parts) {
    j["parts"][ref] = watt;
  }
  j["dc_heat_parts"] = cfg.dc_heat_parts;
  if (cfg.dc) {
    Json& dc = j["dc"];
    dc["layer"] = cfg.dc->layer;
    dc["volt"] = cfg.dc->volt;
    if (cfg.dc->volt_max > cfg.dc->volt_min) {
      dc["volt_min"] = cfg.dc->volt_min;
      dc["volt_max"] = cfg.dc->volt_max;
    }
    dc["nets"] = cfg.dc->nets;
    dc["source"] = {{"ref", cfg.dc->source.ref}};
    dc["bridges"] = Json::array();
    for (const Bridge& b : cfg.dc->bridges) {
      dc["bridges"].push_back({{"ref", b.ref}, {"a", b.net_a}, {"b", b.net_b}, {"ohm", b.ohm}});
    }
    dc["loads"] = Json::array();
    for (const Terminal& t : cfg.dc->loads) {
      Json load = {{"ref", t.ref}, {"name", t.name}, {"amp", t.amp}};
      if (t.watt > 0.0) {
        load["watt"] = t.watt;
      }
      if (!t.pads.empty()) {
        load["pads"] = t.pads;
      }
      dc["loads"].push_back(load);
    }
  }
  if (cfg.crosstalk) {
    Json& xt = j["crosstalk"];
    xt["skip"] = cfg.crosstalk->skip;
    xt["height_mm"] = cfg.crosstalk->height_mm;
    xt["reach_mm"] = cfg.crosstalk->reach_mm;
    xt["speed"] = Json::array();
    for (const SpeedClass& s : cfg.crosstalk->speed) {
      xt["speed"].push_back({s.pattern, s.factor});
    }
  }
  return j.dump(1) + "\n";
}

}  // namespace pm
