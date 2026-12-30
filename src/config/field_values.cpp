#include "config/auto_config.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <regex>

namespace pm {
namespace {

bool same_name(std::string_view a, std::string_view b) {
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
           return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
         });
}

}  // namespace

std::optional<double> parse_quantity(std::string_view text) {
  while (!text.empty() && text.front() == ' ') {
    text.remove_prefix(1);
  }
  // resistor shorthand puts the unit where the decimal point goes: 0R012 is 0.012
  std::string digits;
  size_t i = 0;
  bool point = false;
  for (; i < text.size(); ++i) {
    char c = text[i];
    bool r_as_point = (c == 'R' || c == 'r') && !point && i + 1 < text.size() &&
                      std::isdigit(static_cast<unsigned char>(text[i + 1]));
    if (std::isdigit(static_cast<unsigned char>(c))) {
      digits += c;
    } else if ((c == '.' || r_as_point) && !point) {
      digits += '.';
      point = true;
    } else {
      break;
    }
  }
  double value = 0.0;
  auto res = std::from_chars(digits.data(), digits.data() + digits.size(), value);
  if (digits.empty() || res.ec != std::errc()) {
    return std::nullopt;
  }
  while (i < text.size() && text[i] == ' ') {
    ++i;
  }
  if (i < text.size()) {
    switch (text[i]) {
      case 'u':
        value *= 1e-6;
        break;
      case 'm':
        value *= 1e-3;
        break;
      case 'k':
      case 'K':
        value *= 1e3;
        break;
      case 'M':
        value *= 1e6;
        break;
      default:
        break;
    }
  }
  return value;
}

std::optional<double> field_number(const Footprint& part, std::string_view field) {
  for (const auto& [name, value] : part.fields) {
    if (same_name(name, field)) {
      return parse_quantity(value);
    }
  }
  return std::nullopt;
}

std::optional<std::pair<double, double>> parse_range(std::string_view text) {
  size_t cut = std::string_view::npos, skip = 0;
  for (std::string_view mark : {"..", " to ", "-"}) {
    size_t at = text.find(mark, 1);
    if (at != std::string_view::npos) {
      cut = at;
      skip = mark.size();
      break;
    }
  }
  if (cut == std::string_view::npos) {
    auto one = parse_quantity(text);
    return one ? std::optional(std::pair{*one, *one}) : std::nullopt;
  }
  auto low = parse_quantity(text.substr(0, cut)), high = parse_quantity(text.substr(cut + skip));
  if (!low || !high) {
    return std::nullopt;
  }
  return std::pair{std::min(*low, *high), std::max(*low, *high)};
}

bool in_watts(std::string_view text) {
  while (!text.empty() && text.back() == ' ') {
    text.remove_suffix(1);
  }
  return !text.empty() && (text.back() == 'W' || text.back() == 'w');
}

std::string field_text(const Footprint& part, std::string_view field) {
  for (const auto& [name, value] : part.fields) {
    if (same_name(name, field)) {
      return value;
    }
  }
  return {};
}

void set_field(Footprint& part, std::string_view field, const std::string& text) {
  for (auto& [name, value] : part.fields) {
    if (same_name(name, field)) {
      value = text;
      return;
    }
  }
  part.fields.emplace_back(std::string(field), text);
}

bool looks_like_ground(const std::string& net) {
  static const std::regex ground("(GND|VSS)");
  return std::regex_search(net, ground);
}

bool looks_like_rail(const std::string& net) {
  // common rail spellings; a digit-V-digit like 3V3 or 1V8 anywhere in the name counts too
  static const std::regex rail("(GND|VSS|VCC|VDD|VBUS|VIN|VBAT|VNEG|^\\+|[0-9]V[0-9]|[0-9]V$|[0-9]V_)");
  return net.empty() || std::regex_search(net, rail);
}

}  // namespace pm
