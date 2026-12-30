#pragma once

#include <string_view>
#include <vector>

namespace pm::sexpr {

/// one element of a kicad file: either a bare/quoted atom or a parenthesised list
/// text points into the Document that produced the node, so keep that alive
struct Node {
  std::string_view text;
  std::vector<Node> items;
  bool is_list = false;
  bool quoted = false;

  /// name of a list, i.e. its first atom: "segment" for (segment ...)
  std::string_view head() const;
  bool is(std::string_view name) const { return is_list && head() == name; }

  /// i-th value after the head, counting atoms and lists alike; empty when missing
  std::string_view arg(size_t i) const;
  double num(size_t i, double fallback = 0.0) const;
  size_t arg_count() const { return items.empty() ? 0 : items.size() - 1; }

  /// first child list with this head, or null
  const Node* find(std::string_view name) const;
};

double to_number(std::string_view text, double fallback = 0.0);

}  // namespace pm::sexpr
