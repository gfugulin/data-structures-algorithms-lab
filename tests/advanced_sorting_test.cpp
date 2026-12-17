#include "csel/sorting.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <array>
#include <limits>
#include <map>
#include <numeric>
#include <random>
#include <vector>

namespace {
using Sort = void (*)(std::span<int>, csel::AlgorithmMetrics*);
void verify(const std::vector<int>& input, Sort sort) {
  auto result = input;
  auto expected = input;
  std::stable_sort(expected.begin(), expected.end());
  sort(result, nullptr);
  EXPECT_TRUE(std::is_sorted(result.begin(), result.end()));
  EXPECT_EQ(result, expected);
  std::map<int, std::size_t> before, after;
  for (int x : input) ++before[x];
  for (int x : result) ++after[x];
  EXPECT_EQ(before, after);
}
}
TEST(AdvancedSorting, BoundariesAndDistributions) {
  const std::vector<std::vector<int>> cases = {
    {}, {1}, {2, 1}, {1, 2}, {3, 1, 2}, {4, 3, 2, 1},
    {1, 2, 3, 4, 5}, {5, 5, 5, 5, 5}, {-3, 0, -3, 2, -1},
    {std::numeric_limits<int>::min(), 0, std::numeric_limits<int>::max(), std::numeric_limits<int>::min()},
    {9, -9, 8, -8, 7, -7, 6, -6}, {0, 1, 2, 4, 3, 5, 6}
  };
  for (const auto& input : cases) { verify(input, csel::merge_sort); verify(input, csel::quick_sort); }
}
TEST(AdvancedSorting, SeededDifferentialAndSubspan) {
  std::mt19937 rng(20261218);
  for (int trial = 0; trial < 300; ++trial) {
    std::vector<int> input(rng() % 180);
    for (int& value : input) value = static_cast<int>(rng() % 31) - 15;
    verify(input, csel::merge_sort); verify(input, csel::quick_sort);
  }
  for (auto sort : std::array<Sort, 2>{csel::merge_sort, csel::quick_sort}) {
    std::array data = {99, 3, 1, 2, -99};
    sort(std::span<int>(data).subspan(1, 3), nullptr);
    EXPECT_EQ(data, (std::array{99, 1, 2, 3, -99}));
  }
}
TEST(AdvancedSorting, LargeAndAdversarialDepth) {
  std::vector<int> input(20000);
  std::iota(input.begin(), input.end(), 0);
  for (int mode = 0; mode < 4; ++mode) {
    if (mode == 1) std::reverse(input.begin(), input.end());
    if (mode == 2) for (std::size_t i = 0; i < input.size(); ++i) input[i] = static_cast<int>(i <= input.size()/2 ? i : input.size()-i);
    if (mode == 3) std::fill(input.begin(), input.end(), 7);
    verify(input, csel::merge_sort); verify(input, csel::quick_sort);
    auto data = input; csel::AlgorithmMetrics m;
    csel::quick_sort(data, &m);
    EXPECT_TRUE(std::is_sorted(data.begin(), data.end()));
    EXPECT_LE(m.max_recursion_depth, 16u);
    if (mode == 3) { EXPECT_EQ(m.partitions, 1u); EXPECT_EQ(m.max_recursion_depth, 1u); }
    data = input; m = {}; csel::merge_sort(data, &m);
    EXPECT_TRUE(std::is_sorted(data.begin(), data.end()));
    EXPECT_LE(m.max_recursion_depth, 16u);
  }
}
TEST(AdvancedSorting, InstrumentationDoesNotChangeResults) {
  const std::vector<int> input = {9, -2, 3, 3, 0, -2, 8};
  for (auto sort : std::array<Sort, 2>{csel::merge_sort, csel::quick_sort}) {
    auto plain = input, measured = input;
    csel::AlgorithmMetrics metrics;
    sort(plain, nullptr);
    sort(measured, &metrics);
    EXPECT_EQ(measured, plain);
  }
}
TEST(AdvancedSorting, ExactMetricsAndAccumulation) {
  std::array merge = {2, 1}; csel::AlgorithmMetrics m;
  csel::merge_sort(merge, &m);
  EXPECT_EQ((std::array{1, 2}), merge);
  EXPECT_EQ(m.comparisons, 1u); EXPECT_EQ(m.writes, 2u);
  EXPECT_EQ(m.auxiliary_writes, 2u); EXPECT_EQ(m.iterations, 2u);
  EXPECT_EQ(m.recursive_calls, 3u); EXPECT_EQ(m.max_recursion_depth, 2u);
  EXPECT_EQ(m.shifts, 0u); EXPECT_EQ(m.partitions, 0u);
  m = {}; std::array quick = {5, 5, 5, 5};
  csel::quick_sort(quick, &m);
  EXPECT_EQ(m.comparisons, 11u); EXPECT_EQ(m.iterations, 4u);
  EXPECT_EQ(m.partitions, 1u); EXPECT_EQ(m.recursive_calls, 1u);
  EXPECT_EQ(m.max_recursion_depth, 1u); EXPECT_EQ(m.swaps, 0u);
  EXPECT_EQ(m.writes, 0u); EXPECT_EQ(m.auxiliary_writes, 0u);
  csel::quick_sort(quick, &m);
  EXPECT_EQ(m.partitions, 2u); EXPECT_EQ(m.recursive_calls, 2u);
  EXPECT_EQ(m.max_recursion_depth, 1u);
}
TEST(AdvancedSorting, QuickSortCountsActualSwaps) {
  std::array values = {2, 1};
  csel::AlgorithmMetrics metrics;
  csel::quick_sort(values, &metrics);
  EXPECT_EQ(values, (std::array{1, 2}));
  EXPECT_EQ(metrics.comparisons, 7u);
  EXPECT_EQ(metrics.iterations, 2u);
  EXPECT_EQ(metrics.swaps, 1u);
  EXPECT_EQ(metrics.writes, 2u);
  EXPECT_EQ(metrics.partitions, 1u);
}
TEST(AdvancedSorting, TrivialRangesLeaveExistingMetricsUnchanged) {
  for (auto sort : std::array<Sort, 2>{csel::merge_sort, csel::quick_sort}) {
    csel::AlgorithmMetrics metrics{1, 2, 3, 4, 5, 6, 7, 8, 9};
    std::span<int> empty;
    std::array singleton = {42};
    sort(empty, &metrics);
    sort(singleton, &metrics);
    EXPECT_EQ(singleton[0], 42);
    EXPECT_EQ(metrics.comparisons, 1u); EXPECT_EQ(metrics.writes, 2u);
    EXPECT_EQ(metrics.shifts, 3u); EXPECT_EQ(metrics.iterations, 4u);
    EXPECT_EQ(metrics.auxiliary_writes, 5u); EXPECT_EQ(metrics.swaps, 6u);
    EXPECT_EQ(metrics.partitions, 7u); EXPECT_EQ(metrics.recursive_calls, 8u);
    EXPECT_EQ(metrics.max_recursion_depth, 9u);
  }
}
