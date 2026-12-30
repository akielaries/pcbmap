#pragma once

#include <cmath>
#include <cstdio>

// about the smallest test helper that still tells you which line failed
inline int g_failures = 0;

#define CHECK(cond)                                                    \
  do {                                                                 \
    if (!(cond)) {                                                     \
      std::printf("%s:%d: failed: %s\n", __FILE__, __LINE__, #cond);   \
      ++g_failures;                                                    \
    }                                                                  \
  } while (0)

#define CHECK_NEAR(a, b, tol)                                                                    \
  do {                                                                                           \
    if (std::abs((a) - (b)) > (tol)) {                                                           \
      std::printf("%s:%d: %s = %g, expected %g\n", __FILE__, __LINE__, #a, double(a), double(b)); \
      ++g_failures;                                                                              \
    }                                                                                            \
  } while (0)

inline int test_result() {
  std::printf(g_failures ? "%d checks failed\n" : "ok\n", g_failures);
  return g_failures ? 1 : 0;
}
