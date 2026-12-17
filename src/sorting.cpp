#include "csel/sorting.hpp"
#include <memory>
#include <utility>

namespace csel {
void insertion_sort(std::span<int> values, AlgorithmMetrics* metrics) noexcept {
  for (std::size_t i = 1; i < values.size(); ++i) {
    if (metrics) ++metrics->iterations;
    const int key = values[i];
    std::size_t j = i;
    while (j > 0) {
      if (metrics) ++metrics->comparisons;
      if (values[j - 1] <= key) break;
      values[j] = values[j - 1];
      if (metrics) { ++metrics->writes; ++metrics->shifts; }
      --j;
    }
    values[j] = key;
    if (metrics) ++metrics->writes;
  }
}

namespace {
void record_call(AlgorithmMetrics* metrics, std::size_t depth) noexcept {
  if (metrics) {
    ++metrics->recursive_calls;
    if (depth > metrics->max_recursion_depth) metrics->max_recursion_depth = depth;
  }
}

void merge_range(std::span<int> values, int* buffer, std::size_t lo,
                 std::size_t hi, AlgorithmMetrics* metrics, std::size_t depth) noexcept {
  record_call(metrics, depth);
  if (hi - lo < 2) return;
  const auto mid = lo + (hi - lo) / 2;
  merge_range(values, buffer, lo, mid, metrics, depth + 1);
  merge_range(values, buffer, mid, hi, metrics, depth + 1);
  auto left = lo, right = mid;
  for (auto out = lo; out < hi; ++out) {
    bool take_left;
    if (left == mid) take_left = false;
    else if (right == hi) take_left = true;
    else {
      if (metrics) ++metrics->comparisons;
      take_left = values[left] <= values[right];
    }
    buffer[out] = take_left ? values[left++] : values[right++];
    if (metrics) { ++metrics->iterations; ++metrics->auxiliary_writes; }
  }
  for (auto i = lo; i < hi; ++i) {
    values[i] = buffer[i];
    if (metrics) ++metrics->writes;
  }
}

bool less(int a, int b, AlgorithmMetrics* metrics) noexcept {
  if (metrics) ++metrics->comparisons;
  return a < b;
}

int median_of_three(int a, int b, int c, AlgorithmMetrics* metrics) noexcept {
  if (less(b, a, metrics)) std::swap(a, b);
  if (less(c, b, metrics)) std::swap(b, c);
  if (less(b, a, metrics)) std::swap(a, b);
  return b;
}

void swap_slots(std::span<int> values, std::size_t a, std::size_t b,
                AlgorithmMetrics* metrics) noexcept {
  if (a == b) return;
  std::swap(values[a], values[b]);
  if (metrics) { ++metrics->swaps; metrics->writes += 2; }
}

void quick_range(std::span<int> values, std::size_t lo, std::size_t hi,
                 AlgorithmMetrics* metrics, std::size_t depth) noexcept {
  record_call(metrics, depth);
  while (hi - lo > 1) {
    const int pivot = median_of_three(values[lo], values[lo + (hi - lo) / 2], values[hi - 1], metrics);
    if (metrics) ++metrics->partitions;
    auto lt = lo, i = lo, gt = hi;
    // [lo,lt) < pivot, [lt,i) == pivot, [i,gt) unknown, [gt,hi) > pivot.
    while (i < gt) {
      if (metrics) ++metrics->iterations;
      if (less(values[i], pivot, metrics)) {
        swap_slots(values, lt, i, metrics); ++lt; ++i;
      } else if (less(pivot, values[i], metrics)) {
        --gt; swap_slots(values, i, gt, metrics);
      } else {
        ++i;
      }
    }
    if (lt - lo < hi - gt) {
      if (lt - lo > 1) quick_range(values, lo, lt, metrics, depth + 1);
      lo = gt;
    } else {
      if (hi - gt > 1) quick_range(values, gt, hi, metrics, depth + 1);
      hi = lt;
    }
  }
}
}

void merge_sort(std::span<int> values, AlgorithmMetrics* metrics) {
  if (values.size() < 2) return;
  auto buffer = std::make_unique_for_overwrite<int[]>(values.size());
  merge_range(values, buffer.get(), 0, values.size(), metrics, 1);
}

void quick_sort(std::span<int> values, AlgorithmMetrics* metrics) noexcept {
  if (values.size() < 2) return;
  quick_range(values, 0, values.size(), metrics, 1);
}
}
