#include "dsb/base/strings.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

namespace dsb {
namespace {

TEST(Split, KeepsEmptyParts) {
  const std::vector<std::string_view> parts = Split("a,,b,", ',');
  ASSERT_EQ(parts.size(), 4U);
  EXPECT_EQ(parts[0], "a");
  EXPECT_EQ(parts[1], "");
  EXPECT_EQ(parts[2], "b");
  EXPECT_EQ(parts[3], "");
}

TEST(Split, ReturnsWholeTextWithoutSeparator) {
  const std::vector<std::string_view> parts = Split("dark", ',');
  ASSERT_EQ(parts.size(), 1U);
  EXPECT_EQ(parts[0], "dark");
}

TEST(Split, EmptyInputYieldsOneEmptyPart) {
  EXPECT_EQ(Split("", ',').size(), 1U);
}

TEST(Trim, RemovesAsciiWhitespaceOnBothEnds) {
  EXPECT_EQ(Trim("  \t dark,light \n"), "dark,light");
  EXPECT_EQ(Trim("   "), "");
  EXPECT_EQ(Trim(""), "");
  EXPECT_EQ(Trim("x"), "x");
}

TEST(Join, InsertsSeparatorBetweenElements) {
  const std::vector<std::string> parts{"dark", "compact", "150"};
  EXPECT_EQ(Join(parts, ","), "dark,compact,150");
  EXPECT_EQ(Join(std::vector<std::string>{}, ","), "");
  EXPECT_EQ(Join(std::vector<std::string_view>{"one"}, ", "), "one");
}

TEST(AsciiClasses, OnlyAsciiLettersAndDigitsCount) {
  EXPECT_TRUE(IsAsciiAlnum('a') && IsAsciiAlnum('Z') && IsAsciiAlnum('7'));
  EXPECT_FALSE(IsAsciiAlnum('_') || IsAsciiAlnum('-') || IsAsciiAlnum('\xC3'));
  EXPECT_TRUE(IsAsciiDigit('0') && IsAsciiDigit('9'));
  EXPECT_FALSE(IsAsciiDigit('a') || IsAsciiDigit('\xB2'));
}

TEST(UpperAscii, MapsOnlyAsciiLetters) {
  // 'i' becomes 'I' in every locale, Turkish too (where std::toupper leaves it).
  EXPECT_EQ(UpperAscii('i'), 'I');
  EXPECT_EQ(UpperAscii('Q'), 'Q');
  EXPECT_EQ(UpperAscii('5'), '5');
  EXPECT_EQ(UpperAscii('\xE9'), '\xE9');
}

TEST(ToLowerAscii, LeavesNonAsciiBytesUntouched) {
  EXPECT_EQ(ToLowerAscii("Kijelzők/ÁLLAPOT"), "kijelzők/Állapot");
}

TEST(ToUpperAscii, LeavesNonAsciiBytesUntouched) {
  EXPECT_EQ(ToUpperAscii("Kijelzők/állapot 2"), "KIJELZőK/áLLAPOT 2");
}

TEST(EqualsIgnoreCaseAscii, ComparesLettersCaseInsensitively) {
  EXPECT_TRUE(EqualsIgnoreCaseAscii("Dark", "dARK"));
  EXPECT_FALSE(EqualsIgnoreCaseAscii("dark", "darker"));
  EXPECT_FALSE(EqualsIgnoreCaseAscii("dark", "dork"));
}

TEST(ReplaceAll, ReplacesEveryOccurrence) {
  EXPECT_EQ(ReplaceAll("a-b-c", "-", "--"), "a--b--c");
  EXPECT_EQ(ReplaceAll("aaa", "aa", "b"), "ba");
  EXPECT_EQ(ReplaceAll("none", "x", "y"), "none");
  EXPECT_EQ(ReplaceAll("keep", "", "y"), "keep");
}

TEST(ParseInt, AcceptsOnlyCompleteIntegers) {
  EXPECT_EQ(ParseInt("150"), 150);
  EXPECT_EQ(ParseInt("-7"), -7);
  EXPECT_FALSE(ParseInt("150%").has_value());
  EXPECT_FALSE(ParseInt("").has_value());
  EXPECT_FALSE(ParseInt(" 1").has_value());
  EXPECT_FALSE(ParseInt("99999999999999999999999").has_value());
}

TEST(ParseDouble, AcceptsOnlyCompleteNumbers) {
  EXPECT_EQ(ParseDouble("0.25"), std::optional<double>(0.25));
  EXPECT_EQ(ParseDouble("-1e3"), std::optional<double>(-1000.0));
  EXPECT_FALSE(ParseDouble("1.5px").has_value());
  EXPECT_FALSE(ParseDouble("").has_value());
  EXPECT_FALSE(ParseDouble("1e999").has_value());
}

// The words std::from_chars reads as a double are no decimal numbers.
TEST(ParseDouble, RefusesTheWordsForInfinityAndNotANumber) {
  for (const char* const word : {"nan", "NaN", "-nan", "nan(1)", "inf", "-inf", "infinity"}) {
    EXPECT_FALSE(ParseDouble(word).has_value()) << word;
  }
}

static_assert(LowerAscii('A') == 'a' && LowerAscii('z') == 'z' && LowerAscii('@') == '@'
              && LowerAscii('[') == '[');

TEST(HexDigitValue, ReadsBothCasesAndNothingElse) {
  EXPECT_EQ(HexDigitValue('0'), 0);
  EXPECT_EQ(HexDigitValue('9'), 9);
  EXPECT_EQ(HexDigitValue('a'), 10);
  EXPECT_EQ(HexDigitValue('F'), 15);
  for (const char other : {'g', 'G', '/', ':', '@', '`', ' ', '\0'}) {
    EXPECT_FALSE(HexDigitValue(other).has_value()) << other;
  }
}

}  // namespace
}  // namespace dsb
