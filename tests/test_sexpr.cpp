#include "check.h"
#include "sexpr/parser.h"

int main() {
  using namespace pm::sexpr;
  Document doc = parse("(pad \"1\" smd (at 1.5 -2 90) (net \"A \\\"quoted\\\" net\") (empty))");
  const Node& pad = doc.root;
  CHECK(pad.is("pad"));
  CHECK(pad.arg(0) == "1");
  CHECK(pad.items[1].quoted);
  CHECK(pad.arg(1) == "smd");
  const Node* at = pad.find("at");
  CHECK(at != nullptr);
  CHECK_NEAR(at->num(0), 1.5, 1e-12);
  CHECK_NEAR(at->num(1), -2.0, 1e-12);
  CHECK_NEAR(at->num(2), 90.0, 1e-12);
  CHECK_NEAR(at->num(3, 7.0), 7.0, 1e-12);
  CHECK(pad.find("net")->arg(0) == "A \"quoted\" net");
  CHECK(pad.find("empty")->arg_count() == 0);
  CHECK(pad.find("missing") == nullptr);

  bool threw = false;
  try {
    parse("(open (never closed)");
  } catch (const std::exception&) {
    threw = true;
  }
  CHECK(threw);
  return test_result();
}
