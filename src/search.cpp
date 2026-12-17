#include "csel/search.hpp"

namespace csel {
std::optional<std::size_t> linear_search(std::span<const int> values, int target, AlgorithmMetrics* metrics) noexcept {
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (metrics) { ++metrics->iterations; ++metrics->comparisons; }
    if (values[i] == target) return i;
  }
  return std::nullopt;
}

std::optional<std::size_t> binary_search_first(std::span<const int> values, int target, AlgorithmMetrics* metrics) noexcept {
  std::size_t lo = 0, hi = values.size();
  // All indices below lo are < target; all indices at or above hi are >= target.
  while (lo < hi) {
    const auto mid = lo + (hi - lo) / 2;
    if (metrics) { ++metrics->iterations; ++metrics->comparisons; }
    if (values[mid] < target) lo = mid + 1;
    else hi = mid;
  }
  if (lo < values.size()) {
    if (metrics) ++metrics->comparisons;
    if (values[lo] == target) return lo;
  }
  return std::nullopt;
}
}
