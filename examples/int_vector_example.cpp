#include "csel/int_vector.hpp"
#include <iostream>

int main() {
  csel::IntVector values;
  for (int value : {10, 20, 30}) {
    values.push_back(value);
    std::cout << "added " << value << ": size=" << values.size()
              << " capacity=" << values.capacity() << '\n';
  }
  std::cout << "first=" << values.at(0) << '\n';
  values.pop_back();
  values.reserve(16);
  std::cout << "after removal and reserve: size=" << values.size()
            << " capacity=" << values.capacity() << '\n';
}
