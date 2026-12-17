#include "csel/int_vector.hpp"
#include "csel/search.hpp"
#include <initializer_list>
#include <iostream>

int main() {
  csel::IntVector values;
  for (int value : {4, 1, 4, 9}) values.push_back(value);
  csel::AlgorithmMetrics metrics;
  const auto found = csel::linear_search(values.view(), 4, &metrics);
  std::cout << "unsorted first 4: " << *found << ", comparisons: " << metrics.comparisons << '\n';
  const int sorted[] = {1, 4, 4, 9};
  std::cout << "sorted first 4: " << *csel::binary_search_first(sorted, 4) << '\n';
  std::cout << "missing 7: " << (csel::binary_search_first(sorted, 7) ? "found" : "not found") << '\n';
}
