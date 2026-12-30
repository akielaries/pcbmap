#include "config/auto_config.h"

#include <algorithm>

namespace pm {

void derive_crosstalk(Config& cfg) {
  if (cfg.crosstalk) {
    return;  // the board's pcbmap file brought its own rules
  }
  CrosstalkConfig xt;
  // the same pattern looks_like_rail uses, so supplies and ground are never "signals"
  xt.skip = "(GND|VSS|VCC|VDD|VBUS|VIN|VBAT|VNEG|^\\+|[0-9]V[0-9]|[0-9]V$|[0-9]V_|^$|unconnected)";
  // tracks couple to the nearest plane, so take the thinnest dielectric in the stack
  xt.height_mm = 0.2;
  double thinnest = 1e9;
  for (const StackEntry& s : cfg.stack) {
    if (s.below_mm > 0.0) {
      thinnest = std::min(thinnest, s.below_mm);
    }
  }
  if (thinnest < 1e9) {
    xt.height_mm = thinnest;
  }
  // guesses from the usual net names; anything unrecognised counts as fast, the safe side
  xt.speed = {
      {"RESET|RST|PRESENT|ADDR|ALERT|LED|ENABLE|_EN$|BOOT|TERM|INT_N|IRQ", 0.0},
      {"SDA|SCL|I2C|UART|CS_N|CAN|RS485|TMS|TDI|TDO", 0.25},
  };
  cfg.crosstalk = std::move(xt);
}

void derive_part_power(Config& cfg, const Board& board, std::vector<std::string>& notes) {
  for (const Footprint& part : board.footprints) {
    if (auto watts = field_number(part, kFieldPower)) {
      cfg.parts.emplace_back(part.ref, *watts);
    }
  }
  if (cfg.parts.empty()) {
    notes.push_back("No heat map yet: give the parts that get warm a " + std::string(kFieldPower) +
                    " field (watts) in KiCad.");
  }
}

void derive_config(Config& cfg, const Board& board, std::vector<std::string>& notes) {
  ensure_stack(cfg, board);
  derive_crosstalk(cfg);
  derive_part_power(cfg, board, notes);
  derive_supply(cfg, board, notes);
}

}  // namespace pm
