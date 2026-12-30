#pragma once

#include <cstdint>
#include <vector>

#include "solve/sheet_edges.h"

namespace pm {

/// a resistor network in the general sense: works for volts and amps as well as for
/// degrees and watts
struct Network {
  explicit Network(int nodes)
      : to_ground(nodes, 0.0), inflow(nodes, 0.0), active(nodes, 1), pinned(nodes, 0), pinned_value(nodes, 0.0) {}

  std::vector<Edge> edges;
  std::vector<double> to_ground;     ///< conductance from each node to the zero reference
  std::vector<double> inflow;        ///< current (or heat) pushed into each node
  std::vector<uint8_t> active;       ///< nodes left out are ignored together with their edges
  std::vector<uint8_t> pinned;       ///< nodes held at a known value
  std::vector<double> pinned_value;

  /// optional hint for big systems: nodes given the same number are close together and
  /// will end up at similar values (see solve/pcg.h). numbers must run from 0 without
  /// gaps over the nodes that get solved
  std::vector<int> coarse_group;

  int nodes() const { return static_cast<int>(inflow.size()); }
};

/// node values that balance every node's flows; inactive nodes come back as NaN
/// every active node needs some path to ground or to a pinned node, or this throws
std::vector<double> solve_network(const Network& net);

/// marks as active only the nodes that reach one of the seeds through the edges
void keep_reachable(Network& net, const std::vector<int>& seeds);

}  // namespace pm
