#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "board/board.h"
#include "config/config.h"

namespace pm {

/// fills in everything the board itself can tell us, for runs without a config file
///
/// the layer stack and the crosstalk settings come straight from the layout. part power
/// and the supply path are things kicad does not know, so they are read from fields the
/// user puts on the parts (see the kField names below). whatever is still missing is
/// explained in notes, one plain sentence each, instead of being guessed
void derive_config(Config& cfg, const Board& board, std::vector<std::string>& notes);

/// part fields pcbmap understands; names are matched without regard to case
inline constexpr std::string_view kFieldPower = "Power_W";    ///< heat the part makes, watts
inline constexpr std::string_view kFieldLoad = "Load_A";      ///< current the part draws from the supply
inline constexpr std::string_view kFieldSupply = "Supply_V";  ///< marks where the supply enters, and its voltage
inline constexpr std::string_view kFieldOhm = "Ohm";          ///< resistance of a fuse or shunt in the supply path

/// the pieces of derive_config, usable on their own
void derive_crosstalk(Config& cfg);
void derive_part_power(Config& cfg, const Board& board, std::vector<std::string>& notes);
void derive_supply(Config& cfg, const Board& board, std::vector<std::string>& notes);

/// a field of a part as a number: "0.35", "350m", "10m 1%", "12 V" and "0R012" all work
std::optional<double> field_number(const Footprint& part, std::string_view field);
std::optional<double> parse_quantity(std::string_view text);
/// "9-24", "9..24" or "9 to 24" as a low and high value; a single number gives both
std::optional<std::pair<double, double>> parse_range(std::string_view text);
/// true when the text is given in watts ("7.2W", "500 mW") and not amps
bool in_watts(std::string_view text);
/// a field as stored, empty when the part does not have it
std::string field_text(const Footprint& part, std::string_view field);
/// replaces the field's text, or adds the field
void set_field(Footprint& part, std::string_view field, const std::string& text);

/// true for ground and supply rail names (GND, +5V, VBUS, BP_3V3_AUX, ...)
bool looks_like_rail(const std::string& net);
bool looks_like_ground(const std::string& net);

/// the config as json text, in the format load_config reads
std::string config_to_json(const Config& cfg);

}  // namespace pm
