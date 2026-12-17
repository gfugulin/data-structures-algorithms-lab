#include "csel/benchmark.hpp"
#include <algorithm>
#include <numeric>
#include <random>
#include <stdexcept>

namespace csel::bench {
namespace {
std::uint32_t bounded(std::mt19937& rng, std::uint32_t range) {
  const auto threshold = (std::uint64_t{1} << 32) % range;
  std::uint32_t value;
  do { value = rng(); } while (value < threshold);
  return value % range;
}
}
std::vector<int> dataset(std::string_view distribution, std::size_t n, std::uint32_t seed) {
  if (n > 1000000) throw std::invalid_argument("size exceeds 1000000");
  std::vector<int> values(n);
  std::mt19937 rng(seed);
  if (distribution == "random" || distribution == "duplicates") {
    const unsigned range = distribution == "random" ? 1000000u : 16u;
    for (int& value : values) value = static_cast<int>(bounded(rng, range));
  } else if (distribution == "equal") {
    std::fill(values.begin(), values.end(), 7);
  } else if (distribution == "sorted" || distribution == "reverse" || distribution == "nearly") {
    std::iota(values.begin(), values.end(), 0);
    if (distribution == "reverse") std::reverse(values.begin(), values.end());
    if (distribution == "nearly" && n > 1) {
      const auto swaps = n / 100;
      for (std::size_t i = 0; i < swaps; ++i) {
        const auto a = bounded(rng, static_cast<std::uint32_t>(n));
        const auto b = bounded(rng, static_cast<std::uint32_t>(n));
        std::swap(values[a], values[b]);
      }
    }
  } else throw std::invalid_argument("unknown distribution");
  return values;
}
}
