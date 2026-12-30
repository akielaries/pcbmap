#include "config/config.h"

#include <algorithm>

#include <filesystem>
#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace pm {
namespace {

// ordered so the stack and the parts keep the order they were written in
using Json = nlohmann::ordered_json;
namespace fs = std::filesystem;

Terminal terminal_from(const Json& j) {
  Terminal t;
  t.ref = j.at("ref").get<std::string>();
  t.name = j.value("name", t.ref);
  t.amp = j.value("amp", 0.0);
  t.watt = j.value("watt", 0.0);
  if (j.contains("pads")) {
    t.pads = j.at("pads").get<std::vector<std::string>>();
  }
  return t;
}

DcConfig dc_from(const Json& j) {
  DcConfig dc;
  dc.layer = j.at("layer").get<std::string>();
  dc.volt = j.at("volt").get<double>();
  dc.volt_min = j.value("volt_min", dc.volt);
  dc.volt_max = j.value("volt_max", dc.volt);
  dc.nets = j.at("nets").get<std::vector<std::string>>();
  dc.source = terminal_from(j.at("source"));
  for (const Json& b : j.value("bridges", Json::array())) {
    dc.bridges.push_back({b.at("ref"), b.at("a"), b.at("b"), b.at("ohm")});
  }
  for (const Json& l : j.at("loads")) {
    dc.loads.push_back(terminal_from(l));
  }
  return dc;
}

CrosstalkConfig crosstalk_from(const Json& j) {
  CrosstalkConfig xt;
  xt.skip = j.value("skip", std::string("^$"));
  xt.height_mm = j.at("height_mm").get<double>();
  xt.reach_mm = j.value("reach_mm", 1.5);
  for (const Json& s : j.value("speed", Json::array())) {
    xt.speed.push_back({s.at(0).get<std::string>(), s.at(1).get<double>()});
  }
  return xt;
}

}  // namespace

Config load_config(const std::string& json_path) {
  std::ifstream in(json_path);
  if (!in) {
    throw std::runtime_error("cannot open " + json_path);
  }
  Config cfg;
  try {
    Json j = Json::parse(in);
    fs::path here = fs::absolute(json_path).parent_path();
    cfg.board_path = (here / j.at("board").get<std::string>()).lexically_normal().string();
    cfg.name = j.value("name", fs::path(cfg.board_path).stem().string());
    cfg.cell_mm = j.value("cell_mm", 0.5);
    cfg.plating_um = j.value("plating_um", 20.0);
    if (j.contains("stack")) {
      for (const auto& [layer, s] : j.at("stack").items()) {
        cfg.stack.push_back({layer, s.at("cu_um"), s.at("slab_mm"), s.at("below_mm")});
      }
    }
    if (j.contains("air")) {
      const Json& a = j.at("air");
      cfg.air = {a.value("ambient_c", 25.0), a.value("h_top", 11.0), a.value("h_bottom", 11.0)};
    }
    if (j.contains("parts")) {
      for (const auto& [ref, watt] : j.at("parts").items()) {
        cfg.parts.emplace_back(ref, watt.get<double>());
      }
    }
    cfg.dc_heat_parts = j.value("dc_heat_parts", std::vector<std::string>{});
    if (j.contains("dc")) {
      cfg.dc = dc_from(j.at("dc"));
    }
    if (j.contains("crosstalk")) {
      cfg.crosstalk = crosstalk_from(j.at("crosstalk"));
    }
  } catch (const nlohmann::json::exception& e) {
    throw std::runtime_error(json_path + ": " + e.what());
  }
  return cfg;
}

void settle_supply(Config& cfg) {
  if (!cfg.dc) {
    return;
  }
  DcConfig& dc = *cfg.dc;
  if (dc.volt_max > dc.volt_min) {
    dc.volt = cfg.supply_volt > 0.0 ? std::clamp(cfg.supply_volt, dc.volt_min, dc.volt_max) : dc.volt_min;
  } else {
    dc.volt_min = dc.volt_max = dc.volt;
  }
  for (Terminal& load : dc.loads) {
    if (load.watt > 0.0 && dc.volt > 0.0) {
      load.amp = load.watt / dc.volt;
    }
  }
}

Config config_for_board(const std::string& board_path) {
  Config cfg;
  cfg.board_path = fs::absolute(board_path).lexically_normal().string();
  cfg.name = fs::path(board_path).stem().string();
  cfg.from_board = true;
  return cfg;
}

}  // namespace pm
