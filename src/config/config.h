#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace pm {

struct Board;

/// one copper layer and the laminate that belongs to it
struct StackEntry {
  std::string layer;
  double cu_um = 35.0;     ///< copper thickness
  double slab_mm = 0.0;    ///< laminate that spreads heat sideways together with this layer
  double below_mm = 0.0;   ///< dielectric down to the next copper layer, 0 for the last
};

struct Air {
  double ambient_c = 25.0;
  double h_top = 11.0;     ///< W/m2K off the front face
  double h_bottom = 11.0;  ///< and off the back
};

/// a two-terminal part in the supply path (fuse, shunt) modelled as a plain resistor
struct Bridge {
  std::string ref;
  std::string net_a, net_b;
  double ohm = 0.0;
};

struct Terminal {
  std::string ref;
  std::string name;               ///< label for humans, optional
  std::vector<std::string> pads;  ///< pad numbers; empty means every pad on the supply nets
  double amp = 0.0;
  /// a load behind its own regulator takes constant power, so it draws more amps as the
  /// supply sags: amp = watt / supply volts. 0: amp is fixed
  double watt = 0.0;
};

struct DcConfig {
  std::string layer;  ///< solve on this layer alone; empty: every layer, joined by vias
  double volt = 0.0;  ///< the voltage solved at
  /// for a supply that may be anything in a range (9 to 24 V in); equal when it is fixed
  double volt_min = 0.0, volt_max = 0.0;
  std::vector<std::string> nets;
  Terminal source;
  std::vector<Bridge> bridges;
  std::vector<Terminal> loads;
};

struct SpeedClass {
  std::string pattern;  ///< regular expression matched against the net name
  double factor = 1.0;  ///< 1 fast, 0 static
};

struct CrosstalkConfig {
  std::string skip;         ///< nets matching this are not signals (supplies, ground)
  double height_mm = 0.2;   ///< track height over its reference plane
  double reach_mm = 1.5;    ///< how far to look for a neighbour
  std::vector<SpeedClass> speed;
};

struct Config {
  std::string name;
  std::string board_path;  ///< absolute, resolved against the config file's folder
  double cell_mm = 0.5;
  double plating_um = 20.0;
  std::vector<StackEntry> stack;  ///< empty: derive it from the board's own stack-up
  Air air;
  std::vector<std::pair<std::string, double>> parts;  ///< reference, watts
  std::vector<std::string> dc_heat_parts;             ///< bridges whose loss also heats the board
  std::optional<DcConfig> dc;
  std::optional<CrosstalkConfig> crosstalk;
  /// where in the supply's range to solve; 0 picks the lowest, where currents are highest
  double supply_volt = 0.0;
  bool follow_autosave = true;  ///< read kicad's autosave file when it is newer than the board
};

/// settings for a board; the analysis works the rest out from the board (see auto_config.h)
Config config_for_board(const std::string& board_path);

/// lays the optional settings of a board's pcbmap file over cfg: cell_mm, plating_um, air,
/// stack and crosstalk. a missing file or key changes nothing; a broken file throws
void apply_board_file(Config& cfg, const std::string& file);

/// writes a pcbmap file to `to` from another one, or from a config of the old kind
/// (the one that named its board and listed parts, dc and loads); see docs/config.md
void import_inputs(const std::string& from, const std::string& to);

/// picks the voltage to solve at from the supply's range and turns constant-power
/// loads into amps at that voltage
void settle_supply(Config& cfg);

/// fills cfg.stack from the board's stack-up when the config did not give one
void ensure_stack(Config& cfg, const Board& board);

}  // namespace pm
