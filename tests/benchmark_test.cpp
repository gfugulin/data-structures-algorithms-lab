#include "csel/benchmark.hpp"
#include "csel/search.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <stdexcept>

TEST(BenchmarkDataset, DeterministicAndBounded) {
  for (auto name : {"random", "duplicates", "equal", "sorted", "reverse", "nearly"}) {
    EXPECT_EQ(csel::bench::dataset(name, 1000, 123), csel::bench::dataset(name, 1000, 123));
    EXPECT_TRUE(csel::bench::dataset(name, 0, 123).empty());
  }
  const auto dup = csel::bench::dataset("duplicates", 1000, 1);
  EXPECT_TRUE(std::all_of(dup.begin(), dup.end(), [](int x) { return x >= 0 && x < 16; }));
  const auto sorted = csel::bench::dataset("sorted", 100, 1);
  EXPECT_TRUE(std::is_sorted(sorted.begin(), sorted.end()));
  const auto reverse = csel::bench::dataset("reverse", 100, 1);
  EXPECT_TRUE(std::is_sorted(reverse.rbegin(), reverse.rend()));
  EXPECT_THROW(csel::bench::dataset("invalid", 3, 1), std::invalid_argument);
  EXPECT_THROW(csel::bench::dataset("random", 1000001, 1), std::invalid_argument);
}
TEST(BenchmarkDataset, GoldenSeedAndDistributionProperties) {
  EXPECT_EQ(csel::bench::dataset("random", 5, 5489),
            (std::vector<int>{211612, 869302, 346734, 334585, 404204}));
  const auto equal = csel::bench::dataset("equal", 256, 9);
  EXPECT_TRUE(std::all_of(equal.begin(), equal.end(), [](int x) { return x == 7; }));
  auto nearly = csel::bench::dataset("nearly", 1000, 12);
  std::sort(nearly.begin(), nearly.end());
  EXPECT_EQ(nearly, csel::bench::dataset("sorted", 1000, 12));
}
TEST(BenchmarkDataset, SortedDuplicateSearchHasMatchingFirstIndices) {
  auto data = csel::bench::dataset("duplicates", 100, 123);
  std::sort(data.begin(), data.end());
  for (int target = -1; target <= 16; ++target) {
    const auto first = std::find(data.begin(), data.end(), target);
    const auto lower = std::lower_bound(data.begin(), data.end(), target);
    const bool found = first != data.end();
    ASSERT_EQ(csel::linear_search(data, target).has_value(), found);
    ASSERT_EQ(csel::binary_search_first(data, target).has_value(), found);
    if (found) {
      EXPECT_EQ(first, lower);
      EXPECT_EQ(*csel::linear_search(data, target), static_cast<std::size_t>(first - data.begin()));
      EXPECT_EQ(*csel::binary_search_first(data, target), static_cast<std::size_t>(first - data.begin()));
    }
  }
}
