#include "analysis/analysis.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <sstream>
#include <filesystem>
#include <stdexcept>

#include "analysis/maps.h"
#include "config/auto_config.h"
#include "raster/board_fields.h"
#include "raster/copper_raster.h"
#include "raster/coverage.h"

namespace pm {
namespace {

// copper is drawn once at display resolution and averaged down for the solver
constexpr int kDisplayFactor = 2;
constexpr int kOversample = 4;
// the picture of the copper the viewer shows is far finer than anything the solvers
// need: about 1/16 mm per pixel, drawn twice as fine again and averaged so edges land
// between pixels
constexpr double kPicturePixelMm = 0.0625;
constexpr int kPictureSuper = 2;

class Stopwatch {
 public:
  explicit Stopwatch(Report& report) : report_(report) {}
  void lap(const std::string& stage) {
    auto now = std::chrono::steady_clock::now();
    report_.timings_ms.emplace_back(stage, std::chrono::duration<double, std::milli>(now - last_).count());
    last_ = now;
  }

 private:
  Report& report_;
  std::chrono::steady_clock::time_point last_ = std::chrono::steady_clock::now();
};

void check_stack(const Board& board, const Config& cfg) {
  if (cfg.stack.size() != board.copper_layers.size()) {
    throw std::runtime_error("the stack in the config lists " + std::to_string(cfg.stack.size()) +
                             " layers but the board has " + std::to_string(board.copper_layers.size()));
  }
  for (size_t k = 0; k < cfg.stack.size(); ++k) {
    if (cfg.stack[k].layer != board.copper_layers[k]) {
      throw std::runtime_error("stack layer " + cfg.stack[k].layer + " does not match board layer " +
                               board.copper_layers[k]);
    }
  }
}

// the fuse and shunts warm the board too: add what they burn to the part list
void add_lumped_heat(std::vector<std::pair<std::string, double>>& parts, const Config& cfg, const DcResult& dc) {
  for (const LumpedLoss& loss : dc.lumped) {
    if (std::find(cfg.dc_heat_parts.begin(), cfg.dc_heat_parts.end(), loss.ref) == cfg.dc_heat_parts.end()) {
      continue;
    }
    auto it = std::find_if(parts.begin(), parts.end(), [&](const auto& p) { return p.first == loss.ref; });
    if (it == parts.end()) {
      parts.emplace_back(loss.ref, loss.watt);
    } else {
      it->second += loss.watt;
    }
  }
}

// the full set of maps is always heat, current, voltage drop, crosstalk; for the ones
// that are not there, say in a line what would bring them back
void list_unavailable(Analysis& out, const Config& cfg) {
  auto has = [&](const char* id) {
    return std::any_of(out.maps.begin(), out.maps.end(), [&](const Map& m) { return m.id == id; });
  };
  std::string supply_reason = "needs a Supply_V field on the input part and Load_A fields on the loads";
  for (const std::string& w : out.warnings) {
    if (w.rfind("supply maps skipped", 0) == 0) {
      supply_reason = w;
    }
  }
  if (cfg.dc && cfg.dc->loads.empty()) {
    supply_reason = "needs Load_A fields on the parts that draw current";
  }
  if (!has("heat")) {
    out.unavailable.emplace_back("Heat", "needs a Power_W field on the parts that get warm");
  }
  if (!has("current")) {
    out.unavailable.emplace_back("Current", supply_reason);
    out.unavailable.emplace_back("Voltage drop", supply_reason);
  }
  if (!has("xtalk")) {
    out.unavailable.emplace_back("Crosstalk", "no signal tracks found");
  }
}

}  // namespace

Config config_from_path(const std::string& path) {
  std::filesystem::path file(path);
  const std::string own = ".pcbmap.json";
  std::string name = file.filename().string();
  if (name.size() > own.size() && name.ends_with(own)) {
    file = file.parent_path() / (name.substr(0, name.size() - own.size()) + ".kicad_pcb");
  } else if (file.extension() == ".kicad_pro") {
    file.replace_extension(".kicad_pcb");
  } else if (file.extension() == ".json") {
    throw std::runtime_error(path + " is a config of the old kind. Open the board and bring its numbers in "
                             "with File > Import Inputs, or pcbmap-cli import.");
  }
  return config_for_board(file.string());
}

Analysis analyse(const Board& board, Config cfg) {
  Analysis out;
  derive_config(cfg, board, out.notes);
  settle_supply(cfg);
  ensure_stack(cfg, board);
  check_stack(board, cfg);

  for (const Footprint& part : board.footprints) {
    out.part_rows.push_back({part.ref, part.value, static_cast<int>(part.pads.size()), part.at.x, part.at.y,
                             field_text(part, kFieldPower), field_text(part, kFieldLoad),
                             field_text(part, kFieldSupply), field_text(part, kFieldOhm)});
  }
  out.counts = {static_cast<int>(board.tracks.size() + board.arcs.size()), static_cast<int>(board.vias.size()),
                static_cast<int>(board.fills.size()), static_cast<int>(board.footprints.size())};
  out.unsaved = !board.read_from.empty() && board.read_from != cfg.board_path;
  out.name = cfg.name;
  out.config = cfg;
  out.layers = board.copper_layers;
  out.cells = board_grid(board, cfg.cell_mm);
  out.report.ambient_c = cfg.air.ambient_c;
  Stopwatch watch(out.report);
  int layer_count = static_cast<int>(out.layers.size());
  Mask inside = board_mask(board, out.cells);

  HeatInput heat_in;
  int picture = std::max(kDisplayFactor, static_cast<int>(std::lround(cfg.cell_mm / kPicturePixelMm)));
  picture += picture % kDisplayFactor;
  for (int k = 0; k < layer_count; ++k) {
    // one drawing serves both: the sharp picture and the copper shares for the solvers
    Coverage cover(out.cells.refined(picture * kPictureSuper));
    draw_copper(board, {k, nullptr}, cover.pixels(), cover);
    out.copper_picture.push_back(cover.image(kPictureSuper));
    out.copper.push_back(cover.fraction(picture * kPictureSuper / kDisplayFactor));
    heat_in.copper.push_back(shrink_mean(out.copper.back(), kDisplayFactor));
    double covered = 0.0, cells = 0.0;
    for (int c = 0; c < out.cells.count(); ++c) {
      covered += inside[c] ? heat_in.copper.back().v[c] : 0.0;
      cells += inside[c];
    }
    out.report.copper_cover.push_back(cells > 0 ? covered / cells : 0.0);
  }
  watch.lap("copper");

  heat_in.parts = cfg.parts;
  DcResult dc;
  if (cfg.dc) {
    try {
      dc = solve_dc(board, cfg, out.cells, inside);
      out.report.has_dc = true;
      out.report.supply_volt = cfg.dc->volt;
      out.report.dc_amp = dc.total_amp;
      out.report.copper_heat_w = dc.copper_heat_w;
      out.report.worst_drop_mv = dc.worst_drop_mv;
      out.report.lumped = dc.lumped;
      for (int k = 0; k < layer_count; ++k) {
        heat_in.extra.emplace_back(k, &dc.heat[k]);
      }
      add_lumped_heat(heat_in.parts, cfg, dc);
    } catch (const std::exception& e) {
      out.warnings.push_back(std::string("supply maps skipped: ") + e.what());
    }
    watch.lap("supply");
  }

  // nothing makes heat: skip the solve, the answer is "ambient everywhere"
  HeatResult heat;
  if (!heat_in.parts.empty() || !heat_in.extra.empty()) {
    heat = solve_heat(board, cfg, out.cells, inside, heat_in);
  }
  out.warnings.insert(out.warnings.end(), heat.warnings.begin(), heat.warnings.end());
  out.report.heat_in_w = heat.heat_in_w;
  out.report.heat_out_w = heat.heat_out_w;
  out.report.peak_rise_c = heat.peak_c;
  out.report.parts = heat.parts;
  if (heat.heat_in_w > 0.0) {
    out.maps.push_back(heat_map(heat));
  }
  watch.lap("heat");

  if (out.report.has_dc) {
    out.maps.push_back(current_map(dc));
    out.maps.push_back(drop_map(dc, cfg.dc->volt));
  }

  if (cfg.crosstalk) {
    try {
      CrosstalkResult xt = solve_crosstalk(board, *cfg.crosstalk, out.cells);
      // the coupling picture is finer than the display grid; keep the worst value per pixel
      out.maps.push_back(crosstalk_map(xt, kOversample / kDisplayFactor));
      out.report.pairs = std::move(xt.pairs);
    } catch (const std::exception& e) {
      out.warnings.push_back(std::string("crosstalk map skipped: ") + e.what());
    }
    watch.lap("crosstalk");
  }
  list_unavailable(out, cfg);
  return out;
}

}  // namespace pm
