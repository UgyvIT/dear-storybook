#include "dsb/base/utf8.h"

#include <array>
#include <cstdint>
#include <string>
#include <utility>

#include <gtest/gtest.h>

namespace dsb::utf8 {
namespace {

TEST(Utf8DecodeOne, DecodesEveryEncodingLength) {
  EXPECT_EQ(DecodeOne("A").code_point, U'A');
  EXPECT_EQ(DecodeOne("\xC3\xA1").code_point, U'á');
  EXPECT_EQ(DecodeOne("\xC3\xA1").length, 2U);
  EXPECT_EQ(DecodeOne("\xE2\x82\xAC").code_point, U'€');
  EXPECT_EQ(DecodeOne("\xF0\x9F\x98\x80").code_point, U'\U0001F600');
  EXPECT_EQ(DecodeOne("\xF0\x9F\x98\x80").length, 4U);
}

TEST(Utf8DecodeOne, RejectsMalformedSequencesByConsumingOneByte) {
  const std::array malformed{
      "\x80",              // lone continuation byte
      "\xC3",              // truncated two-byte sequence
      "\xC0\xAF",          // overlong '/'
      "\xE0\x80\xAF",      // overlong three-byte form
      "\xED\xA0\x80",      // UTF-16 surrogate
      "\xF4\x90\x80\x80",  // above U+10FFFF
      "\xFF",              // invalid lead byte
      "\xC3\x41",          // continuation byte missing
  };
  for (const char* text : malformed) {
    const DecodedCodePoint decoded = DecodeOne(text);
    EXPECT_FALSE(decoded.valid) << "input: " << text;
    EXPECT_EQ(decoded.code_point, kReplacementCharacter);
    EXPECT_EQ(decoded.length, 1U);
  }
}

TEST(Utf8Decode, ReplacesInvalidBytesAndContinues) {
  EXPECT_EQ(Decode("a\xFF"
                   "b"),
            U"a�b");
  EXPECT_EQ(Decode("Kijelzők"), U"Kijelzők");
  EXPECT_EQ(Decode(""), U"");
}

TEST(Utf8Encode, RoundTripsThroughDecode) {
  const std::u32string original = U"Állapotcímke ő ű ß € \U0001F600";
  EXPECT_EQ(Decode(Encode(original)), original);
}

TEST(Utf8Encode, SubstitutesUnencodableCodePoints) {
  std::string out;
  AppendEncoded(out, 0xD800);
  AppendEncoded(out, 0x110000);
  EXPECT_EQ(out, "\xEF\xBF\xBD\xEF\xBF\xBD");
}

TEST(Utf8IsValid, DistinguishesWellFormedText) {
  EXPECT_TRUE(IsValid("Árvíztűrő tükörfúrógép"));
  EXPECT_TRUE(IsValid(""));
  EXPECT_FALSE(IsValid("abc\xC3"));
}

TEST(Utf8LowerLetter, LowersLatinGreekAndCyrillicCapitals) {
  for (const auto& [capital, small] :
       {std::pair{U'A', U'a'}, std::pair{U'Z', U'z'}, std::pair{U'\u00C0', U'\u00E0'},  // À
        std::pair{U'\u00DE', U'\u00FE'},                                                // Þ
        std::pair{U'\u0100', U'\u0101'},                                                // Ā
        std::pair{U'\u0150', U'\u0151'},                                                // Ő
        std::pair{U'\u0170', U'\u0171'},                                                // Ű
        std::pair{U'\u0139', U'\u013A'},     // Ĺ, an odd capital
        std::pair{U'\u017D', U'\u017E'},     // Ž
        std::pair{U'\u0130', U'i'},          // İ
        std::pair{U'\u0178', U'\u00FF'},     // Ÿ
        std::pair{U'\u0391', U'\u03B1'},     // Α
        std::pair{U'\u03A9', U'\u03C9'},     // Ω
        std::pair{U'\u0401', U'\u0451'},     // Ё
        std::pair{U'\u042F', U'\u044F'}}) {  // Я
    EXPECT_EQ(LowerLetter(capital), small) << static_cast<std::uint32_t>(capital);
    EXPECT_EQ(LowerLetter(small), small) << static_cast<std::uint32_t>(small);
  }
}

TEST(Utf8LowerLetter, KeepsWhatHasNoCapital) {
  for (const char32_t kept : {U'1', U'_', U'\u00D7', U'\u00DF', U'\u0131', U'\u0138', U'\u0148',
                              U'\u03A2', U'\u4E2D', kReplacementCharacter}) {
    EXPECT_EQ(LowerLetter(kept), kept) << static_cast<std::uint32_t>(kept);
  }
}

TEST(Utf8CountCodePoints, CountsCodePointsNotBytes) {
  EXPECT_EQ(CountCodePoints("ő"), 1U);
  EXPECT_EQ(CountCodePoints("Kijelzők"), 8U);
  EXPECT_EQ(CountCodePoints("a\xFF"), 2U);
}

TEST(Utf8Shorten, CutsToCodePointsEndingInAnEllipsis) {
  EXPECT_EQ(Shorten("Kijelzők", 8), "Kijelzők");
  EXPECT_EQ(Shorten("Kijelzők", 7), "Kijelz…");
  EXPECT_EQ(Shorten("őőőő", 3), "őő…");  // never inside a character
  EXPECT_EQ(Shorten("", 1), "");
}

}  // namespace
}  // namespace dsb::utf8
