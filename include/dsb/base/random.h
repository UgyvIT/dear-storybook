#pragma once

#include <cstdint>
#include <span>

namespace dsb {

/// A small, fast pseudo-random generator (SplitMix64) whose output is identical on every
/// platform and standard library. Fake story data and generated edge cases must reproduce
/// exactly, and std::*_distribution is implementation-defined, so the distributions are
/// implemented here as well.
class Random {
 public:
  static constexpr std::uint64_t kDefaultSeed = 0x5EED;

  explicit Random(std::uint64_t seed = kDefaultSeed) noexcept : state_(seed) {}

  /// The next 64 raw bits.
  std::uint64_t NextU64() noexcept;

  /// A uniformly distributed integer in [min, max] (inclusive), without modulo bias.
  /// Requires min <= max.
  long long NextInt(long long min, long long max) noexcept;

  /// A uniformly distributed double in [0, 1) with 53 bits of randomness.
  double NextDouble() noexcept;

  /// True with the given probability (clamped to [0, 1]).
  bool NextBool(double probability = 0.5) noexcept;

  /// A uniformly chosen element; `items` must not be empty.
  template <class T>
  const T& Pick(std::span<const T> items) noexcept {
    const auto last = static_cast<long long>(items.size()) - 1;
    return items[static_cast<std::size_t>(NextInt(0, last))];
  }

 private:
  std::uint64_t state_;
};

}  // namespace dsb
