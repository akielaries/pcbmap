#pragma once

#include <vector>

#include <Eigen/SparseCore>

namespace pm {

struct PcgStats {
  int iterations = 0;
  double residual = 0.0;  ///< relative to the right-hand side
};

/// conjugate gradients for a big symmetric positive definite system (both triangles stored)
//
/// plain CG crawls on a board: heat has to cross hundreds of cells and each iteration
/// moves it one cell. so besides the usual per-node scaling there is a coarse helper:
/// nodes sharing a number in `group` are lumped into one, that small system is solved
/// exactly, and the answer is spread back as a correction. the coarse problem carries
/// heat across the board in one step and the iterations only polish the local detail
//
/// group may be empty, in which case only the per-node scaling is used
Eigen::VectorXd solve_pcg(const Eigen::SparseMatrix<double>& a, const Eigen::VectorXd& b,
                          const std::vector<int>& group, PcgStats* stats = nullptr);

}  // namespace pm
