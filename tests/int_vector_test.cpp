#include "csel/int_vector.hpp"
#include <gtest/gtest.h>
#include <limits>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include <span>

static_assert(!std::is_copy_constructible_v<csel::IntVector>);
static_assert(!std::is_copy_assignable_v<csel::IntVector>);
static_assert(std::is_nothrow_move_constructible_v<csel::IntVector>);
static_assert(std::is_nothrow_move_assignable_v<csel::IntVector>);
static_assert(std::is_same_v<decltype(std::declval<csel::IntVector&>().view()), std::span<int>>);
static_assert(std::is_same_v<decltype(std::declval<const csel::IntVector&>().view()), std::span<const int>>);
template <typename T>
concept HasTemporaryView = requires(T&& value) { std::move(value).view(); };
static_assert(!HasTemporaryView<csel::IntVector>);
static_assert(!HasTemporaryView<const csel::IntVector>);

TEST(IntVector, EmptyBoundsAndPop) {
  csel::IntVector v;
  EXPECT_TRUE(v.empty()); EXPECT_EQ(v.size(), 0u); EXPECT_EQ(v.capacity(), 0u);
  EXPECT_THROW(v.at(0), std::out_of_range);
  EXPECT_THROW(v.pop_back(), std::out_of_range);
}
TEST(IntVector, GrowthAccessAndRemoval) {
  csel::IntVector v;
  v.push_back(10); EXPECT_EQ(v.capacity(), 1u);
  v.push_back(20); EXPECT_EQ(v.capacity(), 2u);
  v.push_back(30); EXPECT_EQ(v.capacity(), 4u);
  v.at(1) = 21;
  const auto& cv = v;
  EXPECT_EQ(cv.at(0), 10); EXPECT_EQ(cv.at(1), 21); EXPECT_EQ(cv.at(2), 30);
  EXPECT_THROW(cv.at(3), std::out_of_range);
  v.pop_back(); v.pop_back(); v.pop_back();
  EXPECT_TRUE(v.empty()); EXPECT_EQ(v.capacity(), 4u);
  EXPECT_THROW(v.pop_back(), std::out_of_range);
}
TEST(IntVector, ReserveAndOverflowPreserveState) {
  csel::IntVector v; v.push_back(7); v.reserve(8);
  EXPECT_EQ(v.capacity(), 8u); EXPECT_EQ(v.at(0), 7);
  v.reserve(8); v.reserve(2); EXPECT_EQ(v.capacity(), 8u);
  EXPECT_THROW(v.reserve(std::numeric_limits<std::size_t>::max()), std::length_error);
  EXPECT_EQ(v.capacity(), 8u); EXPECT_EQ(v.size(), 1u); EXPECT_EQ(v.at(0), 7);
}
TEST(IntVector, MoveMaintainsBothInvariants) {
  csel::IntVector source; source.push_back(4); source.push_back(5);
  csel::IntVector dest(std::move(source));
  EXPECT_TRUE(source.empty()); EXPECT_EQ(source.capacity(), 0u);
  EXPECT_EQ(dest.at(0), 4); EXPECT_EQ(dest.at(1), 5);
  source.push_back(9); EXPECT_EQ(source.at(0), 9);
  source = std::move(dest);
  EXPECT_TRUE(dest.empty()); EXPECT_EQ(dest.capacity(), 0u);
  EXPECT_EQ(source.at(1), 5);
  dest.push_back(11); EXPECT_EQ(dest.at(0), 11);
  auto* alias = &source; source = std::move(*alias);
  EXPECT_EQ(source.size(), 2u); EXPECT_EQ(source.at(0), 4);
}
TEST(IntVector, RepeatedGrowthKeepsElementsContiguous) {
  csel::IntVector v;
  for (int i = 0; i < 256; ++i) {
    v.push_back(i);
    ASSERT_GE(v.capacity(), v.size());
    for (int j = 0; j <= i; ++j) {
      EXPECT_EQ(v.at(static_cast<std::size_t>(j)), j);
      EXPECT_EQ(&v.at(static_cast<std::size_t>(j)), &v.at(0) + j);
    }
  }
}
TEST(IntVector, CapacityJustAboveMaximumIsRejected) {
  csel::IntVector v;
  v.push_back(42);
  ASSERT_LT(csel::IntVector::max_size(), std::numeric_limits<std::size_t>::max());
  EXPECT_THROW(v.reserve(csel::IntVector::max_size() + 1), std::length_error);
  EXPECT_EQ(v.size(), 1u); EXPECT_EQ(v.capacity(), 1u); EXPECT_EQ(v.at(0), 42);
}
TEST(IntVector, SeededOperationsMatchOracle) {
  csel::IntVector actual; std::vector<int> expected;
  std::mt19937 rng(20261216);
  for (int step = 0; step < 5000; ++step) {
    const auto op = rng() % 4;
    if (op < 2) { const int value = static_cast<int>(rng() % 2001) - 1000; actual.push_back(value); expected.push_back(value); }
    else if (op == 2 && !expected.empty()) { actual.pop_back(); expected.pop_back(); }
    else if (op == 3) { actual.reserve(rng() % 128); }
    ASSERT_EQ(actual.size(), expected.size());
    ASSERT_GE(actual.capacity(), actual.size());
    for (std::size_t i = 0; i < expected.size(); ++i) ASSERT_EQ(actual.at(i), expected[i]);
  }
}
TEST(IntVector, ViewsExposeOnlyLogicalElements) {
  csel::IntVector v;
  EXPECT_TRUE(v.view().empty());
  v.reserve(8); EXPECT_TRUE(v.view().empty());
  v.push_back(1); v.push_back(2);
  auto view = v.view(); ASSERT_EQ(view.size(), 2u);
  view[1] = 7; EXPECT_EQ(v.at(1), 7);
  const auto& cv = v; EXPECT_EQ(cv.view()[1], 7);
  v.pop_back(); EXPECT_EQ(v.view().size(), 1u);
  csel::IntVector moved(std::move(v));
  EXPECT_TRUE(v.view().empty()); EXPECT_EQ(moved.view()[0], 1);
}
