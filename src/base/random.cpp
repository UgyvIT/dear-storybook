#include "dsb/base/random.h"

#include <algorithm>
#include <bit>
#include <cstdint>

namespace dsb {

std::uint64_t Random::NextU64() noexcept {
  // SplitMix64 (Steele, Lea, Flood 2014), public domain reference constants.
  state_ += 0x9E3779B97F4A7C15ULL;
  std::uint64_t z = state_;
  z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31U);
}

long long Random::NextInt(long long min, long long max) noexcept {
  const std::uint64_t range =
      static_cast<std::uint64_t>(max) - static_cast<std::uint64_t>(min) + 1U;
  if (range == 0) {  // the full 64-bit range
    return std::bit_cast<long long>(NextU64());
  }
  // Rejection sampling: discard the lowest (2^64 mod range) values so every residue is equally
  // likely.
  const std::uint64_t threshold = (0U - range) % range;
  std::uint64_t value = NextU64();
  while (value < threshold) {
    value = NextU64();
  }
  // Modular arithmetic on the unsigned representation, then reinterpret as two's complement.
  const std::uint64_t result = static_cast<std::uint64_t>(min) + value % range;
  return std::bit_cast<long long>(result);
}

double Random::NextDouble() noexcept {
  constexpr double kScale = 1.0 / 9007199254740992.0;  // 2^-53
  return static_cast<double>(NextU64() >> 11U) * kScale;
}

bool Random::NextBool(double probability) noexcept {
  return NextDouble() < std::clamp(probability, 0.0, 1.0);
}

}  // namespace dsb
