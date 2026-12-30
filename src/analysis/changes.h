#pragma once

#include <string>
#include <vector>

#include "analysis/analysis.h"

namespace pm {

/// what is different between two runs on the same board, in plain lines:
/// what was edited (vias, tracks, zones and parts added or removed, copper cover), and
/// what that did (hottest point, parts that got warmer or cooler, the spot that moved
/// most, supply current and drop). empty when nothing worth telling changed
std::vector<std::string> describe_changes(const Analysis& before, const Analysis& after);

}  // namespace pm
