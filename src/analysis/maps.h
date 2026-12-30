#pragma once

#include "analysis/analysis.h"

namespace pm {

/// turn solver results into maps with their labels, ranges and plain-language notes
Map heat_map(const HeatResult& heat);
Map current_map(const DcResult& dc, int layer_count);
Map drop_map(const DcResult& dc, double supply_volt, int layer_count);
Map crosstalk_map(const CrosstalkResult& xt, int shrink_by);

}  // namespace pm
