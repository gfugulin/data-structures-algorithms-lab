#pragma once
#include "csel/algorithm_metrics.hpp"
#include <span>

namespace csel {
// Stable in-place ascending sort of the supplied logical range.
void insertion_sort(std::span<int> values, AlgorithmMetrics* metrics = nullptr) noexcept;
// Stable; allocates one buffer before modifying the input and may throw on allocation.
void merge_sort(std::span<int> values, AlgorithmMetrics* metrics = nullptr);
// In-place three-way quicksort; no dynamic allocation by the algorithm.
void quick_sort(std::span<int> values, AlgorithmMetrics* metrics = nullptr) noexcept;
}
