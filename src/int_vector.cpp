#include "csel/int_vector.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

namespace csel {
IntVector::IntVector(IntVector&& other) noexcept
    : data_(std::move(other.data_)), size_(std::exchange(other.size_, 0)),
      capacity_(std::exchange(other.capacity_, 0)) {}

IntVector& IntVector::operator=(IntVector&& other) noexcept {
  if (this != &other) {
    data_ = std::move(other.data_);
    size_ = std::exchange(other.size_, 0);
    capacity_ = std::exchange(other.capacity_, 0);
  }
  return *this;
}

std::size_t IntVector::max_size() noexcept {
  return static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()) / sizeof(int);
}

int& IntVector::at(std::size_t index) {
  if (index >= size_) throw std::out_of_range("IntVector index out of range");
  return data_[index];
}

const int& IntVector::at(std::size_t index) const {
  if (index >= size_) throw std::out_of_range("IntVector index out of range");
  return data_[index];
}

void IntVector::reserve(std::size_t new_capacity) {
  if (new_capacity <= capacity_) return;
  if (new_capacity > max_size()) throw std::length_error("IntVector capacity exceeds max_size");
  auto replacement = std::make_unique<int[]>(new_capacity);
  for (std::size_t i = 0; i < size_; ++i) replacement[i] = data_[i];
  data_ = std::move(replacement);
  capacity_ = new_capacity;
}

void IntVector::push_back(int value) {
  if (size_ == capacity_) {
    if (capacity_ == max_size()) throw std::length_error("IntVector is full");
    const auto next = capacity_ == 0 ? 1 :
        (capacity_ > max_size() / 2 ? max_size() : capacity_ * 2);
    reserve(next);
  }
  data_[size_++] = value;
}

void IntVector::pop_back() {
  if (empty()) throw std::out_of_range("pop_back on empty IntVector");
  --size_;
}
}
