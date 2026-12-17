#include "csel/search.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <limits>
#include <random>
#include <vector>

TEST(Search, BoundaryAndDuplicateCases) {
  const std::vector<int> empty;
  EXPECT_FALSE(csel::linear_search(empty, 1));
  EXPECT_FALSE(csel::binary_search_first(empty, 1));
  const std::vector<int> one = {42};
  EXPECT_EQ(csel::linear_search(one, 42), 0u);
  EXPECT_EQ(csel::binary_search_first(one, 42), 0u);
  EXPECT_FALSE(csel::binary_search_first(one, 41));
  const std::vector<int> unsorted = {3, -1, 3, 0};
  EXPECT_EQ(csel::linear_search(unsorted, 3), 0u);
  EXPECT_EQ(csel::linear_search(unsorted, 0), 3u);
  EXPECT_FALSE(csel::linear_search(unsorted, 4));
  const std::vector<int> sorted = {std::numeric_limits<int>::min(), -1, -1, 0, std::numeric_limits<int>::max()};
  EXPECT_EQ(csel::binary_search_first(sorted, -1), 1u);
  EXPECT_EQ(csel::binary_search_first(sorted, sorted.front()), 0u);
  EXPECT_EQ(csel::binary_search_first(sorted, sorted.back()), 4u);
  EXPECT_FALSE(csel::binary_search_first(sorted, 1));
  const std::vector<int> duplicates = {5, 5, 5, 5};
  EXPECT_EQ(csel::binary_search_first(duplicates, 5), 0u);
  EXPECT_FALSE(csel::binary_search_first(duplicates, 4));
  EXPECT_FALSE(csel::binary_search_first(duplicates, 6));
}

TEST(Search, SeededDifferentialAndLargeInputs) {
  std::mt19937 rng(20261217);
  for (int trial = 0; trial < 200; ++trial) {
    std::vector<int> values(static_cast<std::size_t>(rng() % 120));
    for (auto& x : values) x = static_cast<int>(rng() % 41) - 20;
    const auto original = values;
    const int target = static_cast<int>(rng() % 51) - 25;
    const auto it = std::find(values.begin(), values.end(), target);
    const auto linear = csel::linear_search(values, target);
    ASSERT_EQ(linear.has_value(), it != values.end());
    if (linear) { EXPECT_EQ(*linear, static_cast<std::size_t>(it - values.begin())); }
    EXPECT_EQ(values, original);
    std::sort(values.begin(), values.end());
    const auto sorted = values;
    const auto lower = std::lower_bound(values.begin(), values.end(), target);
    const auto binary = csel::binary_search_first(values, target);
    const bool present = lower != values.end() && *lower == target;
    ASSERT_EQ(binary.has_value(), present);
    if (binary) { EXPECT_EQ(*binary, static_cast<std::size_t>(lower - values.begin())); }
    EXPECT_EQ(values, sorted);
  }
  std::vector<int> large(100000);
  for (std::size_t i = 0; i < large.size(); ++i) large[i] = static_cast<int>(i / 2);
  EXPECT_EQ(csel::binary_search_first(large, 49999), 99998u);
  EXPECT_EQ(csel::linear_search(large, 49999), 99998u);
  EXPECT_FALSE(csel::binary_search_first(large, 50000));
}
