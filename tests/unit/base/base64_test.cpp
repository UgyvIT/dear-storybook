#include "dsb/base/base64.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "support/expected_access.h"

namespace dsb::base64 {
namespace {

std::vector<std::uint8_t> Bytes(std::string_view text) {
  return {text.begin(), text.end()};
}

// RFC 4648, section 10.
const std::array<std::pair<std::string_view, std::string_view>, 7> kVectors{{
    {"", ""},
    {"f", "Zg=="},
    {"fo", "Zm8="},
    {"foo", "Zm9v"},
    {"foob", "Zm9vYg=="},
    {"fooba", "Zm9vYmE="},
    {"foobar", "Zm9vYmFy"},
}};

TEST(Base64, EncodesRfc4648TestVectors) {
  for (const auto& [plain, encoded] : kVectors) {
    EXPECT_EQ(Encode(Bytes(plain)), encoded) << plain;
  }
}

TEST(Base64, DecodesRfc4648TestVectors) {
  for (const auto& [plain, encoded] : kVectors) {
    const auto decoded = Decode(encoded);
    ASSERT_TRUE(decoded) << encoded;
    EXPECT_EQ(*decoded, Bytes(plain)) << encoded;
  }
}

TEST(Base64, RoundTripsAllByteValues) {
  std::vector<std::uint8_t> all(256);
  for (std::size_t i = 0; i < all.size(); ++i) {
    all[i] = static_cast<std::uint8_t>(i);
  }
  const auto decoded = Decode(Encode(all));
  ASSERT_TRUE(decoded);
  EXPECT_EQ(*decoded, all);
}

TEST(Base64, RejectsMalformedInput) {
  EXPECT_FALSE(Decode("Zg="));     // length not a multiple of four
  EXPECT_FALSE(Decode("Zm9v\n"));  // whitespace
  EXPECT_FALSE(Decode("Zm9-"));    // URL-safe alphabet is not accepted
  EXPECT_FALSE(Decode("Z=9v"));    // padding in the middle
  EXPECT_EQ(dsb::testing::ErrorOf(Decode("Zm9-")).context, "offset 3");
}

}  // namespace
}  // namespace dsb::base64
