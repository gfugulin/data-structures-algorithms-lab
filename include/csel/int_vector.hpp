#pragma once

#include <cstddef>
#include <memory>
#include <span>

namespace csel {
class IntVector {
public:
  IntVector() noexcept = default;
  ~IntVector() = default;
  IntVector(const IntVector&) = delete;
  IntVector& operator=(const IntVector&) = delete;
  IntVector(IntVector&& other) noexcept;
  IntVector& operator=(IntVector&& other) noexcept;

  [[nodiscard]] std::size_t size() const noexcept { return size_; }
  [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }
  [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
  [[nodiscard]] static std::size_t max_size() noexcept;
  // Views borrow the current logical elements; see ADR-002 for invalidation.
  [[nodiscard]] std::span<int> view() & noexcept { return {data_.get(), size_}; }
  [[nodiscard]] std::span<const int> view() const & noexcept { return {data_.get(), size_}; }
  std::span<int> view() && = delete;
  std::span<const int> view() const && = delete;
  int& at(std::size_t index);
  const int& at(std::size_t index) const;
  void push_back(int value);
  void pop_back();
  void reserve(std::size_t new_capacity);

private:
  std::unique_ptr<int[]> data_;
  std::size_t size_ = 0;
  std::size_t capacity_ = 0;
};
}
