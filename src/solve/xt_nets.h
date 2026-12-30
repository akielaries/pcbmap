#pragma once

#include <string>
#include <vector>

#include "board/board.h"
#include "config/config.h"

namespace pm {

/// signal nets sorted into groups that count as "the same signal" for crosstalk
/// group 0 means "not a signal" (supplies, ground, unrouted nets)
struct SignalGroups {
  std::vector<int> group_of_net;   ///< by board net index
  std::vector<std::string> names;  ///< by group, names[0] is empty
  std::vector<float> speed;        ///< by group: 1 fast aggressor, 0 never switches
};

/// the two halves of a differential pair (FOO_P / FOO_N) land in one group, because
/// they are meant to couple and should not light each other up
SignalGroups group_signals(const Board& board, const CrosstalkConfig& xt);

}  // namespace pm
