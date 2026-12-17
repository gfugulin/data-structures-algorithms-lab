#include "csel/lab.hpp"
#include <gtest/gtest.h>
#include <span>

TEST(Infrastructure, CompilesCxx20AndLinksLibrary) {
  int value = 42;
  const std::span<int> view(&value, 1);
  EXPECT_EQ(view.front(), 42);
  EXPECT_EQ(csel::infrastructure_version(), 1);
}
