#pragma once
#include "csel/algorithm_metrics.hpp"
#include <cstddef>
#include <optional>
#include <span>

namespace csel {
[[nodiscard]] std::optional<std::size_t> linear_search(std::span<const int> values, int target, AlgorithmMetrics* metrics = nullptr) noexcept;
// Precondition: values is nondecreasing. Returns the first matching index.
[[nodiscard]] std::optional<std::size_t> binary_search_first(std::span<const int> values, int target, AlgorithmMetrics* metrics = nullptr) noexcept;
}
