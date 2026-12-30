#pragma once

#include <string>
#include <vector>

#include "board/board.h"
#include "config/config.h"
#include "config/part_inputs.h"
#include "raster/grid.h"
#include "solve/crosstalk.h"
#include "solve/dc_solver.h"
#include "solve/heat_solver.h"

namespace pm {

/// one thing that can be lit up on the copper: values per layer plus how to show them
struct Map {
  std::string id;
  std::string label;
  std::string unit;
  std::string note;  ///< one plain sentence for people new to the subject
  std::string ramp;  ///< colour ramp name: heat, cool or violet
  double min = 0.0, max = 1.0;
  bool log = false;
  bool sparse = false;  ///< values sit on tracks only, so draw them at full strength
  std::vector<Field> layers;  ///< NaN where the map has nothing to say
};

/// the headline numbers, for the command line and the status bar
struct Report {
  std::vector<double> copper_cover;  ///< share of the board covered, per layer
  bool has_dc = false;
  double supply_volt = 0.0;  ///< the input voltage the supply maps were solved at
  double dc_amp = 0.0, copper_heat_w = 0.0, worst_drop_mv = 0.0;
  std::vector<LumpedLoss> lumped;
  double ambient_c = 25.0;
  double heat_in_w = 0.0, heat_out_w = 0.0, peak_rise_c = 0.0;
  std::vector<PartHeat> parts;
  std::vector<CoupledPair> pairs;
  std::vector<std::pair<std::string, double>> timings_ms;
};

/// one line of the viewer's inputs table: a part and the numbers it has right now
struct PartRow {
  std::string ref, value;
  int pads = 0;
  double x = 0.0, y = 0.0;  ///< where it sits, board mm
  std::string power, load, supply, ohm;
};

/// how much of each thing the board holds, to tell what an edit added or removed
struct BoardCounts {
  int tracks = 0, vias = 0, fills = 0, parts = 0;
};

struct Analysis {
  std::string name;
  Grid cells;                       ///< solver grid
  std::vector<std::string> layers;  ///< front to back
  std::vector<Field> copper;        ///< copper share at twice the solver resolution, for display
  std::vector<Image8> copper_picture;  ///< the same copper, fine enough to zoom into
  std::vector<Map> maps;
  Report report;
  Config config;                    ///< the settings actually used, derived ones filled in
  bool unsaved = false;  ///< read from kicad's autosave: edits that are not saved yet
  BoardCounts counts;
  std::vector<PartRow> part_rows;   ///< every part on the board
  std::vector<std::string> warnings;
  std::vector<std::string> notes;  ///< what the user could add to get more maps
  /// maps that could not be made this time: label, and one line on what they need
  std::vector<std::pair<std::string, std::string>> unavailable;
};

/// everything from a parsed board to finished maps; a stage that cannot run (say, a load
/// that is not connected yet) becomes a warning and the other maps still appear
Analysis analyse(const Board& board, Config cfg);

/// path is a .kicad_pcb, or the .kicad_pro or .pcbmap.json that sits beside one
Config config_from_path(const std::string& path);

std::string format_report(const Analysis& a);

}  // namespace pm
