#include "sexpr/parser.h"

#include <cctype>
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace pm::sexpr {
namespace {

class Parser {
 public:
  explicit Parser(Document& doc) : doc_(doc), p_(doc.buffer.get()), end_(p_ + doc.size) {}

  Node parse_root() {
    skip_space();
    if (p_ == end_ || *p_ != '(') {
      fail("expected '(' at the start");
    }
    return parse_list();
  }

 private:
  [[noreturn]] void fail(const char* what) const {
    throw std::runtime_error(std::string("s-expression: ") + what + " at byte " +
                             std::to_string(p_ - doc_.buffer.get()));
  }

  void skip_space() {
    while (p_ != end_ && std::isspace(static_cast<unsigned char>(*p_))) {
      ++p_;
    }
  }

  Node parse_list() {
    Node list;
    list.is_list = true;
    ++p_;
    for (;;) {
      skip_space();
      if (p_ == end_) {
        fail("missing ')'");
      }
      if (*p_ == ')') {
        ++p_;
        return list;
      }
      if (*p_ == '(') {
        list.items.push_back(parse_list());
      } else if (*p_ == '"') {
        list.items.push_back(parse_string());
      } else {
        list.items.push_back(parse_atom());
      }
    }
  }

  Node parse_atom() {
    const char* start = p_;
    while (p_ != end_ && *p_ != '(' && *p_ != ')' && !std::isspace(static_cast<unsigned char>(*p_))) {
      ++p_;
    }
    Node n;
    n.text = std::string_view(start, p_ - start);
    return n;
  }

  Node parse_string() {
    const char* start = ++p_;
    bool escaped = false;
    while (p_ != end_ && *p_ != '"') {
      if (*p_ == '\\') {
        escaped = true;
        ++p_;
        if (p_ == end_) {
          break;
        }
      }
      ++p_;
    }
    if (p_ == end_) {
      fail("unterminated string");
    }
    Node n;
    n.quoted = true;
    n.text = std::string_view(start, p_ - start);
    ++p_;
    if (escaped) {
      n.text = unescape(n.text);
    }
    return n;
  }

  std::string_view unescape(std::string_view raw) {
    std::string out;
    out.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
      if (raw[i] == '\\' && i + 1 < raw.size()) {
        ++i;
        out += raw[i] == 'n' ? '\n' : raw[i];
      } else {
        out += raw[i];
      }
    }
    doc_.unescaped.push_back(std::move(out));
    return doc_.unescaped.back();
  }

  Document& doc_;
  const char* p_;
  const char* end_;
};

}  // namespace

Document parse(std::string_view text) {
  Document doc;
  doc.size = text.size();
  doc.buffer = std::make_unique<char[]>(text.size() + 1);
  std::copy(text.begin(), text.end(), doc.buffer.get());
  doc.root = Parser(doc).parse_root();
  return doc;
}

Document parse_file(const std::string& path) {
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in) {
    throw std::runtime_error("cannot open " + path);
  }
  std::string text(static_cast<size_t>(in.tellg()), '\0');
  in.seekg(0);
  in.read(text.data(), static_cast<std::streamsize>(text.size()));
  return parse(text);
}

}  // namespace pm::sexpr
