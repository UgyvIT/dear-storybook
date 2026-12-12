#include "dsb/describe/cpp_initializer.h"

#include <array>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/describe/reflector.h"

#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using sample::BadgeProps;
using sample::CardProps;
using sample::TableProps;
using sample::Tone;
using Strings = std::vector<std::string>;

template <class Props>
CppInitializer Initializer(Props& current) {
  Props defaults{};
  return BuildCppInitializer(Reflect(current), Reflect(defaults));
}

TEST(BuildCppInitializer, IsEmptyWhenNothingChanged) {
  BadgeProps props;
  const CppInitializer initializer = Initializer(props);
  EXPECT_TRUE(initializer.designators.empty());
  EXPECT_TRUE(initializer.declarations.empty());
}

TEST(BuildCppInitializer, ListsTheChangedMembersInDeclarationOrder) {
  BadgeProps props;
  props.tone = Tone::Warning;
  props.text = "Waiting for truck";
  const CppInitializer initializer = Initializer(props);
  EXPECT_EQ(initializer.designators,
            (Strings{".text = \"Waiting for truck\"", ".tone = Tone::Warning"}));
  EXPECT_TRUE(initializer.declarations.empty());
}

TEST(BuildCppInitializer, WritesColoursAndVectorsAsFloatLists) {
  CardProps props;
  props.accent = {1.0F, 0.5F, 0.25F, 1.0F};
  props.padding = {4.0F, 2.0F};
  const CppInitializer initializer = Initializer(props);
  EXPECT_EQ(initializer.designators,
            (Strings{".accent = {1.0f, 0.5f, 0.25f, 1.0f}", ".padding = {4.0f, 2.0f}"}));
}

TEST(BuildCppInitializer, NamesTheLimitsOfInfiniteAndUndefinedNumbers) {
  BadgeProps props;
  props.ratio = -std::numeric_limits<double>::infinity();
  props.maxWidth = std::numeric_limits<float>::quiet_NaN();
  const CppInitializer initializer = Initializer(props);
  EXPECT_EQ(initializer.designators,
            (Strings{".maxWidth = std::numeric_limits<float>::quiet_NaN()",
                     ".ratio = -std::numeric_limits<double>::infinity()"}));
}

TEST(BuildCppInitializer, CastsAnEnumValueWithoutAName) {
  BadgeProps props;
  props.tone = static_cast<Tone>(42);
  const CppInitializer initializer = Initializer(props);
  EXPECT_EQ(initializer.designators, (Strings{".tone = static_cast<Tone>(42)"}));
}

TEST(BuildCppInitializer, DeclaresTheArraysItsSpansName) {
  TableProps props;
  static constexpr std::array<std::string_view, 2> kTags{"new", "hot"};
  props.tags = kTags;
  props.rows = {};
  const CppInitializer initializer = Initializer(props);
  EXPECT_EQ(initializer.designators, (Strings{".tags = kTags", ".rows = {}"}));
  EXPECT_EQ(initializer.declarations,
            (Strings{"static const std::string_view kTags[] = {\"new\", \"hot\"};"}));
}

TEST(PascalCaseName, CapitalizesEachRunOfLettersAndDigits) {
  EXPECT_EQ(PascalCaseName("display-status-badge--long-text"), "DisplayStatusBadgeLongText");
  EXPECT_EQ(PascalCaseName("/columns/0/tags"), "Columns0Tags");
  EXPECT_EQ(PascalCaseName("badge--2-columns"), "Badge2Columns");
  EXPECT_EQ(PascalCaseName("maxWidth"), "MaxWidth");
}

TEST(PascalCaseName, CapitalizesInAsciiWhateverTheLocale) {
  EXPECT_EQ(PascalCaseName("id-index"), "IdIndex");
  // Bytes of other characters part words, as before: only ASCII letters and digits name code.
  EXPECT_EQ(PascalCaseName("item-\xC3\xA1r"), "ItemR");
}

TEST(PascalCaseName, IsEmptyWithoutLettersOrDigits) {
  EXPECT_EQ(PascalCaseName(""), "");
  EXPECT_EQ(PascalCaseName("/-/"), "");
}

}  // namespace
}  // namespace dsb::describe
