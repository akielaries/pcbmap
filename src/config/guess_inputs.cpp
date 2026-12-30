#include "config/guess_inputs.h"

#include <algorithm>
#include <cstdio>
#include <regex>

#include "config/auto_config.h"

namespace pm {
namespace {

std::string letters_of(const std::string& ref) {
  size_t n = 0;
  while (n < ref.size() && !std::isdigit(static_cast<unsigned char>(ref[n]))) {
    ++n;
  }
  return ref.substr(0, n);
}

std::string number_text(double v) {
  char buf[32];
  std::snprintf(buf, sizeof buf, "%.3g", v);
  return buf;
}

bool has(const Footprint& part, std::string_view field) {
  return !field_text(part, field).empty();
}

/// "12V", "+12V_JACK" and "3V3" as volts
std::optional<double> volts_in(const std::string& text) {
  static const std::regex pattern("([0-9]+)V([0-9]*)");
  std::smatch m;
  if (!std::regex_search(text, m, pattern)) {
    return std::nullopt;
  }
  return std::stod(m[1].str() + (m[2].length() ? "." + m[2].str() : ""));
}

/// the connector the supply most likely comes in through, with its voltage
const Footprint* find_input(const Board& board, double& volt) {
  static const std::regex input_word("(VIN|JACK|PWR|POWER|DC|\\bIN\\b)", std::regex::icase);
  const Footprint* best = nullptr;
  int best_score = 0;
  for (const Footprint& part : board.footprints) {
    if (letters_of(part.ref) != "J" || part.pads.size() > 4) {
      continue;
    }
    int score = 0;
    std::string names;
    for (const Pad& pad : part.pads) {
      const std::string& net = board.nets[pad.net];
      if (pad.net > 0 && !looks_like_ground(net) && net.rfind("unconnected", 0) != 0) {
        score = std::max(score, (looks_like_rail(net) ? 1 : 0) + (std::regex_search(net, input_word) ? 2 : 0));
        names += " " + net;
      }
    }
    if (score > 0 && std::regex_search(part.value, input_word)) {
      score += 2;
    }
    if (score > best_score) {
      best = &part;
      best_score = score;
      volt = volts_in(part.value).value_or(volts_in(names).value_or(12.0));
    }
  }
  return best;
}

/// resettable fuses get more resistive the smaller they are; this tracks typical
/// datasheet values within a factor of two or so
std::optional<double> fuse_ohm(const Footprint& part) {
  static const std::regex amps("([0-9]*\\.?[0-9]+)\\s*A");
  std::smatch m;
  if (letters_of(part.ref) != "F" || !std::regex_search(part.value, m, amps)) {
    return std::nullopt;
  }
  double hold = std::stod(m[1].str());
  return hold > 0.0 ? std::clamp(0.15 / (hold * hold), 0.005, 2.0) : 0.05;
}

/// heat of a chip from how big it is: a large package is a processor, a small one is not
double chip_watts(size_t pads) {
  return pads >= 200 ? 1.0 : pads >= 64 ? 0.4 : pads >= 20 ? 0.15 : 0.05;
}

}  // namespace

std::vector<PartInput> guess_inputs(const Board& board) {
  std::vector<PartInput> out;
  auto entry = [&](const std::string& ref) -> PartInput& {
    auto it = std::find_if(out.begin(), out.end(), [&](const PartInput& p) { return p.ref == ref; });
    if (it != out.end()) {
      return *it;
    }
    out.push_back({ref, {}, {}, {}, {}});
    return out.back();
  };

  bool have_source = std::any_of(board.footprints.begin(), board.footprints.end(),
                                 [](const Footprint& p) { return has(p, kFieldSupply); });
  double volt = 12.0;
  if (const Footprint* input = have_source ? nullptr : find_input(board, volt)) {
    entry(input->ref).supply = number_text(volt);
  }
  for (const Footprint& part : board.footprints) {
    if (auto ohm = fuse_ohm(part); ohm && !has(part, kFieldOhm)) {
      entry(part.ref).ohm = number_text(*ohm);
    }
    if (letters_of(part.ref) == "U" && part.pads.size() >= 3 && !has(part, kFieldPower)) {
      entry(part.ref).power = number_text(chip_watts(part.pads.size()));
    }
  }

  // loads: mark every chip and connector as one, let the supply tracing keep those
  // that really sit on the supply, and give the kept ones a modest draw
  Board trial = board;
  apply_inputs(trial, out);
  std::vector<std::string> candidates;
  for (Footprint& part : trial.footprints) {
    std::string kind = letters_of(part.ref);
    // a current monitor touches the supply only to measure it and takes next to nothing
    static const std::regex monitor("(INA[0-9]|monitor|sense)", std::regex::icase);
    if (std::regex_search(part.value, monitor)) {
      continue;
    }
    if ((kind == "U" || kind == "J") && part.pads.size() >= 3 && !has(part, kFieldLoad) && !has(part, kFieldSupply)) {
      set_field(part, kFieldLoad, "1");
      candidates.push_back(part.ref);
    }
  }
  Config cfg;
  std::vector<std::string> notes;
  derive_supply(cfg, trial, notes);
  if (cfg.dc) {
    for (const Terminal& load : cfg.dc->loads) {
      if (std::find(candidates.begin(), candidates.end(), load.ref) != candidates.end()) {
        entry(load.ref).load = letters_of(load.ref) == "J" ? "0.5" : "0.1";
      }
    }
  }
  return out;
}

}  // namespace pm
