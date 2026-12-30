#pragma once

#include <deque>
#include <memory>
#include <string>

#include "sexpr/node.h"

namespace pm::sexpr {

/// a parsed file plus the text its nodes point into
struct Document {
  std::unique_ptr<char[]> buffer;
  size_t size = 0;
  /// strings that had escapes are rewritten here; a deque so they never move
  std::deque<std::string> unescaped;
  Node root;
};

/// both throw std::runtime_error with a byte offset when the text is malformed
Document parse(std::string_view text);
Document parse_file(const std::string& path);

}  // namespace pm::sexpr
