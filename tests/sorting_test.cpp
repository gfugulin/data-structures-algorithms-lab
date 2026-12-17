#include "csel/sorting.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <limits>
#include <random>
#include <utility>
#include <vector>

namespace {
void verify(std::vector<int> values) {
  auto expected = values;
  std::stable_sort(expected.begin(), expected.end());
  csel::insertion_sort(values);
  EXPECT_TRUE(std::is_sorted(values.begin(), values.end()));
  EXPECT_EQ(values, expected); // equality with the sorted oracle also verifies the multiset
}
}
TEST(InsertionSort, EdgeCases) {
  verify({}); verify({1}); verify({1, 2, 3}); verify({5, 4, 3, 2, 1});
  verify({2, 2, 2, 2}); verify({0, -4, 2, -4, 7, 0});
  verify({std::numeric_limits<int>::max(), 0, std::numeric_limits<int>::min()});
}
TEST(InsertionSort, SeededDifferential) {
  std::mt19937 rng(20261217);
  for (int trial = 0; trial < 300; ++trial) {
    std::vector<int> values(static_cast<std::size_t>(rng() % 100));
    for (auto& x : values) x = static_cast<int>(rng() % 17) - 8;
    verify(std::move(values));
  }
}
TEST(InsertionSort, RespectsSubspanBoundaries) {
  std::vector<int> values = {99, 3, 1, 2, -99};
  csel::insertion_sort(std::span<int>(values).subspan(1, 3));
  EXPECT_EQ(values, (std::vector<int>{99, 1, 2, 3, -99}));
}
