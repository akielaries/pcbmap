#include "solve/linear_system.h"

#include <limits>
#include <numeric>
#include <stdexcept>

#include <Eigen/SparseCholesky>
#include <Eigen/SparseCore>

#include "solve/pcg.h"

namespace pm {
namespace {

using Matrix = Eigen::SparseMatrix<double>;

// a direct factorisation is exact and quick for one sheet of copper, but its memory and
// time blow up once several layers are stacked; past this size iterate instead
constexpr int kDirectLimit = 150000;

Eigen::VectorXd solve_direct(const Matrix& m, const Eigen::VectorXd& rhs) {
  Eigen::SimplicialLDLT<Matrix> solver(m);
  if (solver.info() != Eigen::Success) {
    throw std::runtime_error("network solve failed: some copper has no path to a reference");
  }
  return solver.solve(rhs);
}

}  // namespace

std::vector<double> solve_network(const Network& net) {
  int n = net.nodes();
  // unknowns are the active nodes that are not pinned
  std::vector<int> unknown(n, -1);
  int count = 0;
  for (int k = 0; k < n; ++k) {
    if (net.active[k] && !net.pinned[k]) {
      unknown[k] = count++;
    }
  }

  Eigen::VectorXd diag = Eigen::VectorXd::Zero(count);
  Eigen::VectorXd rhs = Eigen::VectorXd::Zero(count);
  std::vector<Eigen::Triplet<double>> entries;
  entries.reserve(2 * net.edges.size() + count);
  for (int k = 0; k < n; ++k) {
    if (unknown[k] >= 0) {
      diag[unknown[k]] = net.to_ground[k];
      rhs[unknown[k]] = net.inflow[k];
    }
  }
  for (const Edge& e : net.edges) {
    if (!net.active[e.a] || !net.active[e.b]) {
      continue;
    }
    int ua = unknown[e.a], ub = unknown[e.b];
    if (ua >= 0) {
      diag[ua] += e.g;
    }
    if (ub >= 0) {
      diag[ub] += e.g;
    }
    if (ua >= 0 && ub >= 0) {
      entries.emplace_back(ua, ub, -e.g);
      entries.emplace_back(ub, ua, -e.g);
    } else if (ua >= 0) {
      rhs[ua] += e.g * net.pinned_value[e.b];
    } else if (ub >= 0) {
      rhs[ub] += e.g * net.pinned_value[e.a];
    }
  }
  for (int u = 0; u < count; ++u) {
    entries.emplace_back(u, u, diag[u]);
  }

  std::vector<double> out(n, std::numeric_limits<double>::quiet_NaN());
  for (int k = 0; k < n; ++k) {
    if (net.active[k] && net.pinned[k]) {
      out[k] = net.pinned_value[k];
    }
  }
  if (count == 0) {
    return out;
  }

  Matrix m(count, count);
  m.setFromTriplets(entries.begin(), entries.end());
  Eigen::VectorXd x;
  if (count <= kDirectLimit) {
    x = solve_direct(m, rhs);
  } else {
    std::vector<int> group;
    if (!net.coarse_group.empty()) {
      group.resize(count);
      for (int k = 0; k < n; ++k) {
        if (unknown[k] >= 0) {
          group[unknown[k]] = net.coarse_group[k];
        }
      }
    }
    x = solve_pcg(m, rhs, group);
  }
  for (int k = 0; k < n; ++k) {
    if (unknown[k] >= 0) {
      out[k] = x[unknown[k]];
    }
  }
  return out;
}

void keep_reachable(Network& net, const std::vector<int>& seeds) {
  // union-find over the edges, then keep the groups that hold a seed
  std::vector<int> parent(net.nodes());
  std::iota(parent.begin(), parent.end(), 0);
  auto root = [&](int k) {
    while (parent[k] != k) {
      parent[k] = parent[parent[k]];
      k = parent[k];
    }
    return k;
  };
  for (const Edge& e : net.edges) {
    parent[root(e.a)] = root(e.b);
  }
  std::vector<uint8_t> wanted(net.nodes(), 0);
  for (int s : seeds) {
    wanted[root(s)] = 1;
  }
  for (int k = 0; k < net.nodes(); ++k) {
    net.active[k] = net.active[k] && wanted[root(k)];
  }
}

}  // namespace pm
