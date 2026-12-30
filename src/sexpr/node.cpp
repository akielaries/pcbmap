#include "sexpr/node.h"

#include <charconv>

namespace pm::sexpr {

std::string_view Node::head() const {
  if (!is_list || items.empty() || items.front().is_list) {
    return {};
  }
  return items.front().text;
}

std::string_view Node::arg(size_t i) const {
  if (i + 1 >= items.size() || items[i + 1].is_list) {
    return {};
  }
  return items[i + 1].text;
}

double Node::num(size_t i, double fallback) const {
  return to_number(arg(i), fallback);
}

const Node* Node::find(std::string_view name) const {
  for (const Node& n : items) {
    if (n.is(name)) {
      return &n;
    }
  }
  return nullptr;
}

double to_number(std::string_view text, double fallback) {
  double value = fallback;
  auto res = std::from_chars(text.data(), text.data() + text.size(), value);
  if (res.ec != std::errc()) {
    return fallback;
  }
  return value;
}

}  // namespace pm::sexpr
