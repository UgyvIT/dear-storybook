#include <cstddef>
#include <cstdint>
#include <span>

#include <gtest/gtest.h>

#include "dsb_embed/EmbedSample.h"

namespace dsb::testing {
namespace {

// tests/unit/cmake/data/embed_sample.bin holds byte (i * 37) % 256 at offset i: 37 bytes, so the
// generated array ends with a partial line and contains 0x00 and values above 0x7f.
constexpr std::size_t kSampleSize = 37;

TEST(DsbEmbed, CompilesTheFileBytesIn) {
  const std::span<const unsigned char> bytes = EmbedSample();
  ASSERT_EQ(bytes.size(), kSampleSize);
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    EXPECT_EQ(bytes[i], (i * 37) % 256) << "offset " << i;
  }
}

TEST(DsbEmbed, KeepsTheBytesInAlignedStaticStorage) {
  EXPECT_EQ(EmbedSample().data(), EmbedSample().data());
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(EmbedSample().data()) % 16, 0U);
}

}  // namespace
}  // namespace dsb::testing
