#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace dsb::describe::detail {

/// A growable, contiguous array of bool with the part of std::vector's interface that ArgBuffers
/// and the list operations use. std::vector<bool> packs its elements into bits, so it has no
/// data() and cannot back a std::span<const bool>.
class BoolArray {
 public:
  using value_type = bool;

  [[nodiscard]] bool* data() noexcept { return values_.get(); }
  [[nodiscard]] const bool* data() const noexcept { return values_.get(); }
  [[nodiscard]] std::size_t size() const noexcept { return size_; }
  [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
  [[nodiscard]] bool* begin() noexcept { return data(); }
  [[nodiscard]] bool* end() noexcept { return data() + size_; }
  [[nodiscard]] const bool* begin() const noexcept { return data(); }
  [[nodiscard]] const bool* end() const noexcept { return data() + size_; }

  /// Replaces the elements with [first, last).
  template <class Iterator>
  void assign(Iterator first, Iterator last) {
    const auto count = static_cast<std::size_t>(std::distance(first, last));
    Values values = Allocate(count);
    std::copy(first, last, values.get());
    values_ = std::move(values);
    size_ = count;
  }

  /// Keeps the first `count` elements; new ones are false.
  void resize(std::size_t count) {
    Values values = Allocate(count);
    std::copy_n(data(), std::min(size_, count), values.get());
    values_ = std::move(values);
    size_ = count;
  }

 private:
  // A plain array is the one standard container that holds bool contiguously and addressably.
  using Values = std::unique_ptr<bool[]>;  // NOLINT(*-avoid-c-arrays)

  // `count` elements, all false.
  static Values Allocate(std::size_t count) {
    return std::make_unique<bool[]>(count);  // NOLINT(*-avoid-c-arrays)
  }

  Values values_;
  std::size_t size_ = 0;
};

/// The storage ArgBuffers owns for the elements of a viewed list of T.
template <class T>
using OwnedElements = std::conditional_t<std::is_same_v<T, bool>, BoolArray, std::vector<T>>;

}  // namespace dsb::describe::detail
