#include "dsb/core/mode_matrix.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/core/mode_parser.h"

namespace dsb {
namespace {

std::vector<std::string> Ids(const std::vector<std::string>& expressions,
                             const ModeAxisLists& lists = {}, const ModeSpace& space = {}) {
  Expected<std::vector<Mode>> modes = ExpandModeMatrix(expressions, space, lists);
  EXPECT_TRUE(modes) << (modes ? "" : modes.error().ToString());
  std::vector<std::string> ids;
  for (const Mode& mode : modes ? *modes : std::vector<Mode>{}) {
    ids.push_back(ModeId(mode));
  }
  return ids;
}

using Strings = std::vector<std::string>;

TEST(ExpandModeMatrix, ReproducesTheSpecCliExample) {
  // dearstorybook test --modes dark,light --scale 100,150
  ModeAxisLists lists;
  lists.scales = "100,150";
  EXPECT_EQ(Ids({"dark,light"}, lists), (Strings{"dark-normal-100", "dark-normal-150",
                                                 "light-normal-100", "light-normal-150"}));
}

TEST(ExpandModeMatrix, KeepsAOneValuePerAxisExpressionAsOneMode) {
  EXPECT_EQ(Ids({"light,compact,125"}), (Strings{"light-compact-125"}));
}

TEST(ExpandModeMatrix, TakesTheCartesianProductInCanonicalAxisOrder) {
  EXPECT_EQ(Ids({"150,100,compact,spacious"}), (Strings{"dark-compact-150", "dark-compact-100",
                                                        "dark-spacious-150", "dark-spacious-100"}));
}

TEST(ExpandModeMatrix, UnitesExpressionsWithoutDuplicates) {
  EXPECT_EQ(Ids({"dark;light", "dark,150"}),
            (Strings{"dark-normal-100", "light-normal-100", "dark-normal-150"}));
}

// An empty expression, or one of commas only, would otherwise add the base mode, dark here.
TEST(ExpandModeMatrix, LeavesOutEmptyExpressions) {
  EXPECT_EQ(Ids({"light;"}), (Strings{"light-normal-100"}));
  EXPECT_EQ(Ids({"light;; ", " ", "compact"}), (Strings{"light-normal-100", "dark-compact-100"}));
  EXPECT_EQ(Ids({";"}), (Strings{"dark-normal-100"}));  // nothing at all: the base, as for {}
  EXPECT_EQ(Ids({"light; , ", ","}), (Strings{"light-normal-100"}));
}

TEST(IsBlankModeList, TakesSpacesAndCommasForNothing) {
  EXPECT_TRUE(IsBlankModeList(""));
  EXPECT_TRUE(IsBlankModeList(" , ,"));
  EXPECT_FALSE(IsBlankModeList(" ,dark"));
  EXPECT_FALSE(IsBlankModeList(";"));  // in an axis list, a token like any other
}

TEST(ExpandModeMatrix, IgnoresRepeatedAlternatives) {
  EXPECT_EQ(Ids({"dark,Dark,dark"}), (Strings{"dark-normal-100"}));
}

TEST(ExpandModeMatrix, AddsAxisListsToEveryExpression) {
  ModeAxisLists lists;
  lists.viewports = "phone";
  EXPECT_EQ(Ids({"dark", "light"}, lists),
            (Strings{"dark-normal-100-v.phone", "light-normal-100-v.phone"}));
}

TEST(ExpandModeMatrix, UsesTheAxisListsAloneWhenNoExpressionIsGiven) {
  ModeAxisLists lists;
  lists.themes = "dark,light";
  lists.densities = "compact";
  EXPECT_EQ(Ids({}, lists), (Strings{"dark-compact-100", "light-compact-100"}));
}

TEST(ExpandModeMatrix, YieldsTheBaseForNothing) {
  Mode base;
  base.theme = "light";
  const Expected<std::vector<Mode>> modes = ExpandModeMatrix({}, ModeSpace{}, {}, base);
  ASSERT_TRUE(modes);
  ASSERT_EQ(modes->size(), 1U);
  EXPECT_EQ(modes->front(), base);
}

TEST(ExpandModeMatrix, ReadsAxisListsWithTheirAxisForced) {
  ModeAxisLists lists;
  lists.viewports = "100";
  const Expected<std::vector<Mode>> modes = ExpandModeMatrix({}, ModeSpace{}, lists);
  ASSERT_FALSE(modes);
  EXPECT_NE(modes.error().message.find("'100' is not a viewport"), std::string::npos);
}

TEST(ExpandModeMatrix, ReportsUnknownTokens) {
  const std::vector<std::string> expressions{"dark,drak"};
  const Expected<std::vector<Mode>> modes = ExpandModeMatrix(expressions, ModeSpace{});
  ASSERT_FALSE(modes);
  EXPECT_EQ(modes.error().context, "drak");
}

TEST(ExpandModeMatrix, ValidatesTheExpandedModes) {
  const std::vector<std::string> expressions{"dark,10"};
  EXPECT_FALSE(ExpandModeMatrix(expressions, ModeSpace{}));
}

TEST(ExpandModeMatrix, RefusesMatricesThatAreTooLarge) {
  ModeSpace space;
  ModeAxisLists lists;
  std::string scales;
  for (int scale = 100; scale < 400; scale += 1) {
    scales += std::to_string(scale) + ",";
  }
  lists.scales = scales;
  const std::vector<std::string> expressions{"dark,light"};
  const Expected<std::vector<Mode>> modes = ExpandModeMatrix(expressions, space, lists);
  ASSERT_FALSE(modes);
  EXPECT_NE(modes.error().message.find("more than 256 modes"), std::string::npos);
  const Expected<std::vector<Mode>> lists_alone = ExpandModeMatrix({}, space, lists);
  ASSERT_FALSE(lists_alone);
  EXPECT_EQ(lists_alone.error().message, "The axis lists expand to more than 256 modes");
}

// Each expression stays under the limit, and together they pass it: the modes of all count.
TEST(ExpandModeMatrix, RefusesExpressionsThatTogetherAreTooLarge) {
  std::string scales;
  for (int scale = 100; scale < 200; ++scale) {
    scales += "," + std::to_string(scale);
  }
  const std::vector<std::string> expressions{"compact" + scales, "normal" + scales,
                                             "spacious" + scales};
  ASSERT_EQ(Ids({expressions[0], expressions[1]}).size(), 200U);
  const Expected<std::vector<Mode>> modes = ExpandModeMatrix(expressions, ModeSpace{});
  ASSERT_FALSE(modes);
  EXPECT_EQ(modes.error().message, "The mode matrix expands to more than 256 modes");
  EXPECT_EQ(modes.error().context, expressions[2]);
}

TEST(ExpandModeMatrix, StartsFromTheHostsDefaultMode) {
  ModeSpace space;
  space.themes = {"day", "night"};
  space.accents = {"brand"};
  space.locales = {"hu"};
  EXPECT_EQ(
      Ids({"day;night"}, {}, space),
      (std::vector<std::string>{"day-normal-100-a.brand-l.hu", "night-normal-100-a.brand-l.hu"}));
  EXPECT_EQ(Ids({}, {}, space), (std::vector<std::string>{"day-normal-100-a.brand-l.hu"}));
}

}  // namespace
}  // namespace dsb
