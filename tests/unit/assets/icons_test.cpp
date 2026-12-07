#include "dsb/assets/icons.h"

#include <algorithm>
#include <optional>
#include <span>
#include <string>

#include <gtest/gtest.h>

#include "dsb/assets/icons_lucide.h"

namespace dsb::assets {
namespace {

TEST(LucideIcons, ListsEveryNameSortedAndUnique) {
  const std::span<const IconInfo> icons = LucideIcons();
  EXPECT_EQ(icons.size(), icons::kLucideIconCount);
  EXPECT_TRUE(std::ranges::is_sorted(icons, {}, &IconInfo::name));
  EXPECT_EQ(std::ranges::adjacent_find(icons, {}, &IconInfo::name), icons.end());
}

TEST(LucideIcons, StayInTheirCodePointRange) {
  for (const IconInfo& icon : LucideIcons()) {
    EXPECT_GE(icon.code_point, icons::kLucideFirst) << icon.name;
    EXPECT_LE(icon.code_point, icons::kLucideLast) << icon.name;
  }
  // The private use area of the Basic Multilingual Plane fits ImGui's 16-bit ImWchar.
  EXPECT_GE(icons::kLucideFirst, 0xE000U);
  EXPECT_LE(icons::kLucideLast, 0xF8FFU);
}

TEST(FindLucideIcon, FindsIconsByName) {
  EXPECT_EQ(FindLucideIcon("search"), icons::kSearch);
  EXPECT_EQ(FindLucideIcon("chevron-down"), icons::kChevronDown);
  EXPECT_EQ(FindLucideIcon("a-arrow-down"), icons::kAArrowDown);  // the first entry
}

TEST(FindLucideIcon, ResolvesAliasesToTheSameGlyph) {
  EXPECT_EQ(FindLucideIcon("alert-triangle"), FindLucideIcon("triangle-alert"));
  EXPECT_EQ(icons::kAlertTriangle, icons::kTriangleAlert);
}

TEST(FindLucideIcon, RejectsUnknownNames) {
  EXPECT_EQ(FindLucideIcon(""), std::nullopt);
  EXPECT_EQ(FindLucideIcon("Search"), std::nullopt);  // names are case-sensitive
  EXPECT_EQ(FindLucideIcon("no-such-icon"), std::nullopt);
  EXPECT_EQ(FindLucideIcon("zzzz"), std::nullopt);  // past the last entry
}

TEST(IconUtf8, EncodesPrivateUseCodePointsInThreeBytes) {
  EXPECT_EQ(IconUtf8(icons::kSearch), "\xEE\x85\x91");  // U+E151
  EXPECT_EQ(IconUtf8(U'A'), "A");
}

}  // namespace
}  // namespace dsb::assets
