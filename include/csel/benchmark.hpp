#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace csel::bench {
// Synthetic values are nonnegative and below 1,000,000; the seed is explicit.
std::vector<int> dataset(std::string_view distribution, std::size_t n, std::uint32_t seed);
}
