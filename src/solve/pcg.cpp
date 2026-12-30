#include "solve/pcg.h"

#include <algorithm>
#include <stdexcept>

#include <Eigen/SparseCholesky>

namespace pm {
namespace {

using Matrix = Eigen::SparseMatrix<double>;
using Vector = Eigen::VectorXd;

constexpr double kTolerance = 1e-7;
constexpr int kMaxIterations = 2000;

// the lumped system: entry (I, J) is the sum of all entries between groups I and J
class Coarse {
 public:
  Coarse(const Matrix& a, const std::vector<int>& group) : group_(group) {
    int groups = group.empty() ? 0 : *std::max_element(group.begin(), group.end()) + 1;
    if (groups == 0) {
      return;
    }
    std::vector<Eigen::Triplet<double>> entries;
    entries.reserve(a.nonZeros());
    for (int col = 0; col < a.outerSize(); ++col) {
      for (Matrix::InnerIterator it(a, col); it; ++it) {
        entries.emplace_back(group[it.row()], group[col], it.value());
      }
    }
    Matrix lumped(groups, groups);
    lumped.setFromTriplets(entries.begin(), entries.end());
    factor_.compute(lumped);
    if (factor_.info() != Eigen::Success) {
      throw std::runtime_error("network solve failed: the coarse system is singular");
    }
    small_ = Vector::Zero(groups);
  }

  // adds the coarse correction for residual r to z
  void correct(const Vector& r, Vector& z) {
    if (small_.size() == 0) {
      return;
    }
    small_.setZero();
    for (Eigen::Index k = 0; k < r.size(); ++k) {
      small_[group_[k]] += r[k];
    }
    Vector fix = factor_.solve(small_);
    for (Eigen::Index k = 0; k < z.size(); ++k) {
      z[k] += fix[group_[k]];
    }
  }

 private:
  const std::vector<int>& group_;
  Eigen::SimplicialLDLT<Matrix> factor_;
  Vector small_;
};

}  // namespace

Vector solve_pcg(const Matrix& a, const Vector& b, const std::vector<int>& group, PcgStats* stats) {
  Coarse coarse(a, group);
  Vector inv_diag = a.diagonal().cwiseInverse();
  auto precondition = [&](const Vector& r, Vector& z) {
    z = inv_diag.cwiseProduct(r);
    coarse.correct(r, z);
  };

  Vector x = Vector::Zero(b.size());
  Vector r = b, z(b.size()), ap(b.size());
  precondition(r, z);
  Vector p = z;
  double rz = r.dot(z);
  double target = kTolerance * b.norm();
  int it = 0;
  for (; it < kMaxIterations && r.norm() > target; ++it) {
    ap.noalias() = a * p;
    double alpha = rz / p.dot(ap);
    x += alpha * p;
    r -= alpha * ap;
    precondition(r, z);
    double rz_next = r.dot(z);
    p = z + (rz_next / rz) * p;
    rz = rz_next;
  }
  if (stats) {
    stats->iterations = it;
    stats->residual = b.norm() > 0.0 ? r.norm() / b.norm() : 0.0;
  }
  if (r.norm() > target) {
    throw std::runtime_error("network solve did not converge");
  }
  return x;
}

}  // namespace pm
