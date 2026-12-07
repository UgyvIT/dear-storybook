#include "dsb/assets/fonts.h"

#include <cctype>
#include <cstdint>
#include <ios>
#include <memory>
#include <span>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "truetype.h"

namespace dsb::assets {
namespace {

using testing::TrueTypeFont;

std::uint64_t Fnv1a(std::span<const unsigned char> bytes) {
  std::uint64_t hash = 0xCBF29CE484222325U;
  for (const unsigned char byte : bytes) {
    hash = (hash ^ byte) * 0x100000001B3U;
  }
  return hash;
}

std::unique_ptr<TrueTypeFont> Open(Font font) {
  return TrueTypeFont::Open(FontBytes(font));
}

class EveryFont : public ::testing::TestWithParam<Font> {};

TEST_P(EveryFont, IsAValidTrueTypeFile) {
  const std::span<const unsigned char> bytes = FontBytes(GetParam());
  ASSERT_GE(bytes.size(), 4U);
  EXPECT_EQ(bytes[0], 0x00);  // sfnt version 1.0: TrueType outlines
  EXPECT_EQ(bytes[1], 0x01);
  EXPECT_EQ(bytes[2], 0x00);
  EXPECT_EQ(bytes[3], 0x00);
  EXPECT_NE(Open(GetParam()), nullptr);
}

TEST_P(EveryFont, HasAFileName) {
  EXPECT_TRUE(FontFileName(GetParam()).ends_with(".ttf"));
}

// "Inter-Regular.ttf" -> "InterRegular".
std::string TestName(const ::testing::TestParamInfo<Font>& param_info) {
  const std::string_view file = FontFileName(param_info.param);
  std::string name;
  for (const char c : file.substr(0, file.find('.'))) {
    if (std::isalnum(static_cast<unsigned char>(c)) != 0) {
      name += c;
    }
  }
  return name;
}

INSTANTIATE_TEST_SUITE_P(Fonts, EveryFont, ::testing::ValuesIn(kAllFonts), TestName);

// The fonts are part of the snapshot contract: changing their bytes changes every baseline. A
// change must be deliberate, so the expected size and FNV-1a hash are pinned here and in
// assets/fonts/README.md.
TEST(Fonts, ArePinned) {
  EXPECT_EQ(FontBytes(Font::kInterRegular).size(), 411640U);
  EXPECT_EQ(Fnv1a(FontBytes(Font::kInterRegular)), 0xC97B49922F93865AU);
  EXPECT_EQ(FontBytes(Font::kInterSemiBold).size(), 419744U);
  EXPECT_EQ(Fnv1a(FontBytes(Font::kInterSemiBold)), 0x4BA321D959BFB994U);
  EXPECT_EQ(FontBytes(Font::kJetBrainsMonoRegular).size(), 273900U);
  EXPECT_EQ(Fnv1a(FontBytes(Font::kJetBrainsMonoRegular)), 0x4A1B35E9FC6920D2U);
  EXPECT_EQ(FontBytes(Font::kLucideIcons).size(), 1065624U);
  EXPECT_EQ(Fnv1a(FontBytes(Font::kLucideIcons)), 0xDA0819D04FFFD015U);
}

TEST(Fonts, StayAtTheSameAddress) {
  EXPECT_EQ(FontBytes(Font::kInterRegular).data(), FontBytes(Font::kInterRegular).data());
}

TEST(Fonts, CoverLatinTextAndPunctuation) {
  for (const Font font : {Font::kInterRegular, Font::kInterSemiBold, Font::kJetBrainsMonoRegular}) {
    const std::unique_ptr<TrueTypeFont> reader = Open(font);
    ASSERT_NE(reader, nullptr);
    for (const char32_t code_point : {U'A', U'z', U'0', U'{', U'é', U'ő', U'€'}) {
      EXPECT_TRUE(reader->HasGlyph(code_point)) << FontFileName(font) << " lacks U+" << std::hex
                                                << static_cast<std::uint32_t>(code_point);
    }
  }
}

TEST(Fonts, MonospaceHasOneAdvanceWidth) {
  const std::unique_ptr<TrueTypeFont> mono = Open(Font::kJetBrainsMonoRegular);
  ASSERT_NE(mono, nullptr);
  EXPECT_EQ(mono->AdvanceWidth(U'i'), mono->AdvanceWidth(U'W'));
  EXPECT_EQ(mono->AdvanceWidth(U'0'), mono->AdvanceWidth(U'.'));
}

TEST(Fonts, TheIconFontDrawsEveryLucideIcon) {
  const std::unique_ptr<TrueTypeFont> lucide = Open(Font::kLucideIcons);
  ASSERT_NE(lucide, nullptr);
  for (const IconInfo& icon : LucideIcons()) {
    EXPECT_TRUE(lucide->HasGlyph(icon.code_point)) << icon.name;
  }
  EXPECT_TRUE(lucide->HasGlyph(icons::kSearch));
  EXPECT_TRUE(lucide->HasGlyph(icons::kChevronDown));
}

}  // namespace
}  // namespace dsb::assets
