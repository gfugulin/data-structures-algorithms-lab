#include "csel/search.hpp"
#include "csel/sorting.hpp"
#include <gtest/gtest.h>
#include <array>
#include <limits>

TEST(AlgorithmMetrics, LinearAndBinaryCountsAccumulate) {
  const std::array values = {1, 2, 2, 4};
  csel::AlgorithmMetrics m;
  EXPECT_EQ(csel::linear_search(values, 2, &m), 1u);
  EXPECT_EQ(m.iterations, 2u); EXPECT_EQ(m.comparisons, 2u);
  EXPECT_EQ(csel::binary_search_first(values, 2, &m), 1u);
  EXPECT_EQ(m.iterations, 5u); EXPECT_EQ(m.comparisons, 6u);
  EXPECT_EQ(m.writes, 0u); EXPECT_EQ(m.shifts, 0u);
  m = {};
  EXPECT_FALSE(csel::binary_search_first(values, 9, &m));
  EXPECT_EQ(m.iterations, 2u); EXPECT_EQ(m.comparisons, 2u);
}
TEST(AlgorithmMetrics, EmptyInputDoesNotRecordOperations) {
  csel::AlgorithmMetrics m;
  std::span<int> empty;
  EXPECT_FALSE(csel::linear_search(empty, 7, &m));
  EXPECT_FALSE(csel::binary_search_first(empty, 7, &m));
  csel::insertion_sort(empty, &m);
  EXPECT_EQ(m.comparisons, 0u); EXPECT_EQ(m.iterations, 0u);
  EXPECT_EQ(m.writes, 0u); EXPECT_EQ(m.shifts, 0u);
}
TEST(AlgorithmMetrics, InsertionCountsWritesAndShifts) {
  std::array values = {3, 1, 2};
  csel::AlgorithmMetrics m;
  csel::insertion_sort(values, &m);
  EXPECT_EQ((std::array{1, 2, 3}), values);
  EXPECT_EQ(m.iterations, 2u); EXPECT_EQ(m.comparisons, 3u);
  EXPECT_EQ(m.shifts, 2u); EXPECT_EQ(m.writes, 4u);
  m = {}; std::array equal = {1, 1, 1};
  csel::insertion_sort(equal, &m);
  EXPECT_EQ(m.comparisons, 2u); EXPECT_EQ(m.shifts, 0u); EXPECT_EQ(m.writes, 2u);
}
TEST(AlgorithmMetrics, CountersWrapModuloUnsignedRange) {
  const auto max = std::numeric_limits<std::size_t>::max();
  csel::AlgorithmMetrics m{max, max, max, max};
  std::array values = {2, 1};
  csel::insertion_sort(values, &m);
  EXPECT_EQ(m.comparisons, 0u);
  EXPECT_EQ(m.iterations, 0u);
  EXPECT_EQ(m.shifts, 0u);
  EXPECT_EQ(m.writes, 1u);
}

TEST(AlgorithmMetrics, OptionalMetricsPreserveResults) {
  const std::array input = {0, 2, 2, 9};
  csel::AlgorithmMetrics metrics;
  for (int target : {-1, 0, 2, 9, 10}) {
    EXPECT_EQ(csel::linear_search(input, target), csel::linear_search(input, target, &metrics));
    EXPECT_EQ(csel::binary_search_first(input, target), csel::binary_search_first(input, target, &metrics));
  }
  std::array a = {3, 1, 2, 1};
  auto b = a;
  csel::insertion_sort(a);
  csel::insertion_sort(b, &metrics);
  EXPECT_EQ(a, b);
}
