#include "csel/int_vector.hpp"
#include "csel/sorting.hpp"
#include <initializer_list>
#include <iostream>

int main() {
  for (int algorithm = 0; algorithm < 3; ++algorithm) {
    csel::IntVector values;
    for (int value : {3, -1, 3, 2}) values.push_back(value);
    csel::AlgorithmMetrics metrics;
    if (algorithm == 0) { std::cout << "insertion: "; csel::insertion_sort(values.view(), &metrics); }
    else if (algorithm == 1) { std::cout << "merge: "; csel::merge_sort(values.view(), &metrics); }
    else { std::cout << "quick: "; csel::quick_sort(values.view(), &metrics); }
    for (int value : values.view()) std::cout << value << ' ';
    std::cout << " comparisons=" << metrics.comparisons << " primary writes=" << metrics.writes;
    if (algorithm == 1) std::cout << " auxiliary writes=" << metrics.auxiliary_writes;
    if (algorithm == 2) std::cout << " partitions=" << metrics.partitions;
    std::cout << '\n';
  }
}
