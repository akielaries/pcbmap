#include "board/board.h"
#include "config/config.h"

namespace pm {

void ensure_stack(Config& cfg, const Board& board) {
  if (!cfg.stack.empty()) {
    return;
  }
  // walk the board's stack-up: every copper layer gets the dielectric below it, and
  // half of the dielectric on each side as its share of sideways-spreading laminate
  std::vector<StackEntry> stack;
  double above = 0.0, gap = 0.0;
  bool seen_copper = false;
  for (const StackItem& item : board.stackup) {
    if (item.type == "copper") {
      if (seen_copper) {
        stack.back().below_mm = gap;
        stack.back().slab_mm = above / 2.0 + gap / 2.0;
        above = gap;
      }
      double um = item.thickness_mm > 0.0 ? item.thickness_mm * 1000.0 : 35.0;
      stack.push_back({item.name, um, 0.0, 0.0});
      seen_copper = true;
      gap = 0.0;
    } else if (seen_copper && (item.type == "core" || item.type == "prepreg")) {
      gap += item.thickness_mm;
    }
  }
  if (!stack.empty()) {
    stack.back().slab_mm = above / 2.0;
  }
  if (stack.size() != board.copper_layers.size()) {
    // no usable stack-up in the file: assume an evenly split 1.6 mm board
    stack.clear();
    size_t n = board.copper_layers.size();
    double d = n > 1 ? 1.6 / static_cast<double>(n - 1) : 1.6;
    for (size_t k = 0; k < n; ++k) {
      bool outer = k == 0 || k + 1 == n;
      stack.push_back({board.copper_layers[k], 35.0, outer ? d / 2.0 : d, k + 1 == n ? 0.0 : d});
    }
  }
  cfg.stack = std::move(stack);
}

}  // namespace pm
