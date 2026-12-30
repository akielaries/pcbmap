#include "config/config.h"

#include <algorithm>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace pm {
namespace {

// ordered so the stack and the parts keep the order they were written in
using Json = nlohmann::ordered_json;
namespace fs = std::filesystem;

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

Json read_json(const std::string& file) {
  std::ifstream in(file);
  if (!in) {
    throw std::runtime_error("cannot open " + file);
  }
  return Json::parse(in);
}

std::string text(double v) {
  std::ostringstream os;
  os << v;
  return os.str();
}

// the old kind of config spread a part's numbers over "parts" and "dc"; gather them
// back onto the parts they belong to
Json parts_of_old_config(const Json& j) {
  Json parts = Json::object();
  Json watts = j.value("parts", Json::object());
  for (const auto& [ref, watt] : watts.items()) {
    parts[ref]["Power_W"] = text(watt.get<double>());
  }
  if (!j.contains("dc")) {
    return parts;
  }
  const Json& dc = j.at("dc");
  double volt = dc.at("volt").get<double>();
  double low = dc.value("volt_min", volt), high = dc.value("volt_max", volt);
  parts[dc.at("source").at("ref").get<std::string>()]["Supply_V"] =
      high > low ? text(low) + "-" + text(high) : text(volt);
  Json bridges = dc.value("bridges", Json::array());
  for (const Json& b : bridges) {
    parts[b.at("ref").get<std::string>()]["Ohm"] = text(b.at("ohm").get<double>());
  }
  Json loads = dc.value("loads", Json::array());
  for (const Json& l : loads) {
    double watt = l.value("watt", 0.0);
    parts[l.at("ref").get<std::string>()]["Load_A"] = watt > 0.0 ? text(watt) + "W" : text(l.value("amp", 0.0));
  }
  return parts;
}

}  // namespace

void apply_board_file(Config& cfg, const std::string& file) {
  if (!fs::exists(file)) {
    return;
  }
  try {
    Json j = read_json(file);
    cfg.cell_mm = j.value("cell_mm", cfg.cell_mm);
    cfg.plating_um = j.value("plating_um", cfg.plating_um);
    if (j.contains("stack")) {
      cfg.stack.clear();
      for (const auto& [layer, s] : j.at("stack").items()) {
        cfg.stack.push_back({layer, s.at("cu_um"), s.at("slab_mm"), s.at("below_mm")});
      }
    }
    if (j.contains("air")) {
      const Json& a = j.at("air");
      cfg.air = {a.value("ambient_c", cfg.air.ambient_c), a.value("h_top", cfg.air.h_top),
                 a.value("h_bottom", cfg.air.h_bottom)};
    }
    if (j.contains("crosstalk")) {
      cfg.crosstalk = crosstalk_from(j.at("crosstalk"));
    }
  } catch (const nlohmann::json::exception& e) {
    throw std::runtime_error(file + ": " + e.what());
  }
}

void import_inputs(const std::string& from, const std::string& to) {
  Json out;
  try {
    Json j = read_json(from);
    // only the old kind names its board
    bool old = j.contains("board");
    out["parts"] = old ? parts_of_old_config(j) : j.value("parts", Json::object());
    // the old stack and air were hand copies of what the board and preferences now give
    for (const char* key : {"cell_mm", "plating_um", "stack", "air"}) {
      if (!old && j.contains(key)) {
        out[key] = j.at(key);
      }
    }
    if (j.contains("crosstalk")) {
      out["crosstalk"] = j.at("crosstalk");
    }
  } catch (const nlohmann::json::exception& e) {
    throw std::runtime_error(from + ": " + e.what());
  }
  std::ofstream file(to);
  file << out.dump(1) << "\n";
  if (!file) {
    throw std::runtime_error("cannot write " + to);
  }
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
  return cfg;
}

}  // namespace pm
