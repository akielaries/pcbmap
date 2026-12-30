#pragma once

#include <vector>

#include "board/board.h"
#include "config/part_inputs.h"

namespace pm {

/// rough starting values for a board nobody has filled in yet
///
/// a layout does not say what its parts consume, so these are rules of thumb: the
/// supply input is the small connector on a rail named like an input, its voltage comes
/// from a name ("12V IN", +12V_JACK), a fuse's resistance from its current rating, chip
/// heat from the size of the package, and loads are whatever hangs on the supply.
/// good enough to light the maps and see where copper is thin; real numbers should
/// replace the ones that matter. parts that already have a value are left alone
std::vector<PartInput> guess_inputs(const Board& board);

}  // namespace pm
