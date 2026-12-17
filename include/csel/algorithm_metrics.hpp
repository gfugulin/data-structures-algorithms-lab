#pragma once
#include <cstddef>

namespace csel {
// Counters accumulate across calls; reset by assigning {}. See ADR-002.
struct AlgorithmMetrics {
  std::size_t comparisons = 0;
  std::size_t writes = 0;
  std::size_t shifts = 0;
  std::size_t iterations = 0;
  std::size_t auxiliary_writes = 0;
  std::size_t swaps = 0;
  std::size_t partitions = 0;
  std::size_t recursive_calls = 0;
  std::size_t max_recursion_depth = 0;
};
}
