#include "dsb/describe/cpp_snippet.h"

#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/describe/reflector.h"

#include "support/golden.h"
#include "support/sample_components.h"

// NOLINTBEGIN(readability-identifier-naming,misc-non-private-member-variables-in-classes)
namespace snippet_fixture {
namespace {

struct Footer {
  std::string_view primaryLabel = "Save";
  std::string_view secondaryLabel = "Cancel";
};

template <class V>
void Describe(Footer& f, V& v) {
  v.field("primaryLabel", f.primaryLabel);
  v.field("secondaryLabel", f.secondaryLabel);
}

/// The props' member initializer differs from Footer's own defaults.
struct DialogProps {
  Footer footer{.primaryLabel = "OK"};
  std::vector<Footer> extra;
  std::uint64_t big = 0;
  std::int64_t small = 0;
  long double precise = 0.0L;
};

template <class V>
void Describe(DialogProps& p, V& v) {
  v.field("footer", p.footer);
  v.field("extra", p.extra);
  v.field("big", p.big);
  v.field("small", p.small);
  v.field("precise", p.precise);
}

struct Tagged {
  std::span<const std::string_view> tags;
};

template <class V>
void Describe(Tagged& t, V& v) {
  v.field("tags", t.tags);
}

/// Spans of pointers, optionals of braced values, and two spans whose array names meet.
struct ListsProps {
  std::span<const char* const> names;
  std::span<const char*> labels;
  std::optional<sample::Color> tint;
  std::optional<sample::Size2> size;
  std::optional<std::vector<float>> weights;
  std::span<const std::string_view> footerTags;
  Tagged footer;
};

template <class V>
void Describe(ListsProps& p, V& v) {
  v.field("names", p.names);
  v.field("labels", p.labels);
  v.field("tint", p.tint);
  v.field("size", p.size);
  v.field("weights", p.weights);
  v.field("footerTags", p.footerTags);
  v.field("footer", p.footer);
}

}  // namespace
}  // namespace snippet_fixture
// NOLINTEND(readability-identifier-naming,misc-non-private-member-variables-in-classes)

namespace dsb::describe {
namespace {

using sample::BadgeProps;
using sample::TableProps;
using sample::Tone;

template <class Props>
std::string Snippet(Props& current, const SnippetOptions& options = {}) {
  Props defaults{};
  return BuildCppSnippet(Reflect(current), Reflect(defaults), options);
}

SnippetOptions Unwrapped() {
  SnippetOptions options;
  options.wrap_column = 1000;
  return options;
}

TEST(BuildCppSnippet, PassesEmptyPropsWhenNothingChanged) {
  BadgeProps props;
  EXPECT_EQ(Snippet(props), "Badge(\"##id\", {});\n");
}

TEST(BuildCppSnippet, ListsChangedFieldsInDeclarationOrder) {
  BadgeProps props;
  props.tone = Tone::Warning;  // assigned first, declared second
  props.text = "Waiting for truck";
  EXPECT_EQ(Snippet(props),
            "Badge(\"##id\", {.text = \"Waiting for truck\", .tone = Tone::Warning});\n");
}

TEST(BuildCppSnippet, WritesNumbersInTheirShortestTypedForm) {
  BadgeProps props;
  props.maxWidth = 140.0F;
  props.count = -4;
  props.ratio = 0.05;
  props.limit = 7;
  EXPECT_EQ(Snippet(props),
            "Badge(\"##id\", {.maxWidth = 140.0f, .count = -4, .limit = 7, .ratio = 0.05});\n");
}

// The line ends of text pasted from Windows too, and DEL, which is not printable either.
TEST(BuildCppSnippet, EscapesStringLiterals) {
  BadgeProps props;
  props.note =
      "say \"hi\"\\\r\n\t\x01"
      "1\x7F";
  EXPECT_EQ(Snippet(props),
            "Badge(\"##id\", {.note = \"say \\\"hi\\\"\\\\\\r\\n\\t\\0011\\177\"});\n");
}

// Bytes that are not UTF-8 keep their value without making the source file something else.
TEST(BuildCppSnippet, KeepsUtf8TextAndEscapesOtherBytes) {
  BadgeProps props;
  props.text = "Kijelző \xE9\xFF";
  EXPECT_EQ(Snippet(props), "Badge(\"##id\", {.text = \"Kijelző \\351\\377\"});\n");
}

TEST(BuildCppSnippet, CastsEnumValuesWithoutAName) {
  BadgeProps props;
  props.tone = static_cast<Tone>(42);
  EXPECT_EQ(Snippet(props), "Badge(\"##id\", {.tone = static_cast<Tone>(42)});\n");
}

TEST(BuildCppSnippet, ComparesNestedMembersWithTheStructsOwnDefaults) {
  snippet_fixture::DialogProps props;
  props.footer.secondaryLabel = "Back";
  // primaryLabel must stay: omitting it would give Footer's default "Save", not "OK".
  EXPECT_EQ(
      Snippet(props),
      "Dialog(\"##id\", {.footer = {.primaryLabel = \"OK\", .secondaryLabel = \"Back\"}});\n");
}

TEST(BuildCppSnippet, WritesStructsEqualToTheirDefaultsAsEmptyBraces) {
  snippet_fixture::DialogProps props;
  props.footer = {};
  EXPECT_EQ(Snippet(props), "Dialog(\"##id\", {.footer = {}});\n");
}

TEST(BuildCppSnippet, WritesVectorsOfStructsAsBracedLists) {
  snippet_fixture::DialogProps props;
  props.extra = {{.primaryLabel = "A"}, {}};
  EXPECT_EQ(Snippet(props), "Dialog(\"##id\", {.extra = {{.primaryLabel = \"A\"}, {}}});\n");
}

TEST(BuildCppSnippet, SpellsExtremeIntegersAndLongDoubles) {
  snippet_fixture::DialogProps props;
  props.big = std::numeric_limits<std::uint64_t>::max();
  props.small = std::numeric_limits<std::int64_t>::min();
  props.precise = 0.5L;
  EXPECT_EQ(Snippet(props, Unwrapped()),
            "Dialog(\"##id\", {.big = 18446744073709551615ULL, "
            ".small = (-9223372036854775807 - 1), .precise = 0.5L});\n");
}

TEST(BuildCppSnippet, WritesOptionals) {
  TableProps props;
  props.highlight = 42.5F;
  props.footer.reset();
  EXPECT_EQ(Snippet(props), "Table(\"##id\", {.highlight = 42.5f, .footer = std::nullopt});\n");

  TableProps engaged;
  engaged.footer = sample::CardFooter{.primaryLabel = "Go"};
  EXPECT_EQ(Snippet(engaged), "Table(\"##id\", {.footer = CardFooter{.primaryLabel = \"Go\"}});\n");
}

TEST(BuildCppSnippet, DeclaresAStaticArrayForEachChangedSpan) {
  TableProps props;
  static constexpr std::array<std::string_view, 2> kTags{"new", "hot"};
  props.tags = kTags;
  EXPECT_EQ(Snippet(props),
            "static const std::string_view kTags[] = {\"new\", \"hot\"};\n"
            "Table(\"##id\", {.tags = kTags});\n");
}

// A const in front would make the characters const, not the pointers: "const const char*" is
// not C++ at all.
TEST(BuildCppSnippet, DeclaresSpansOfPointersWithTheirOwnConst) {
  snippet_fixture::ListsProps props;
  static constexpr std::array<const char*, 2> kNames{"a", "b"};
  static std::array<const char*, 1> labels{"c"};
  props.names = kNames;
  props.labels = labels;
  EXPECT_EQ(Snippet(props, Unwrapped()),
            "static const char* const kNames[] = {\"a\", \"b\"};\n"
            "static const char* kLabels[] = {\"c\"};\n"
            "Lists(\"##id\", {.names = kNames, .labels = kLabels});\n");
}

// std::optional has no constructor that takes a braced list, and {} would leave it empty.
TEST(BuildCppSnippet, NamesTheTypeOfOptionalsThatHoldABracedValue) {
  snippet_fixture::ListsProps props;
  props.tint = sample::Color{0.5F, 0.25F, 1.0F, 1.0F};
  props.size = sample::Size2{4.0F, 2.0F};
  props.weights = std::vector<float>{0.5F, 0.25F};
  EXPECT_EQ(Snippet(props, Unwrapped()),
            "Lists(\"##id\", {.tint = Color{0.5f, 0.25f, 1.0f, 1.0f}, .size = Size2{4.0f, 2.0f}, "
            ".weights = std::vector<float>{0.5f, 0.25f}});\n");
  snippet_fixture::ListsProps empty;
  empty.weights = std::vector<float>{};
  EXPECT_EQ(Snippet(empty, Unwrapped()), "Lists(\"##id\", {.weights = std::vector<float>{}});\n");
}

TEST(BuildCppSnippet, NumbersArraysWhoseNamesMeet) {
  snippet_fixture::ListsProps props;
  static constexpr std::array<std::string_view, 1> kOwn{"a"};
  static constexpr std::array<std::string_view, 1> kFooters{"b"};
  props.footerTags = kOwn;
  props.footer.tags = kFooters;
  EXPECT_EQ(Snippet(props, Unwrapped()),
            "static const std::string_view kFooterTags[] = {\"a\"};\n"
            "static const std::string_view kFooterTags2[] = {\"b\"};\n"
            "Lists(\"##id\", {.footerTags = kFooterTags, .footer = {.tags = kFooterTags2}});\n");
}

TEST(BuildCppSnippet, WritesEmptySpansAsEmptyBraces) {
  TableProps props;
  props.columns = {};
  EXPECT_EQ(Snippet(props), "Table(\"##id\", {.columns = {}});\n");
}

TEST(BuildCppSnippet, MatchesTheReviewedGoldens) {
  TableProps table;
  static constexpr std::array<sample::Column, 2> kColumns{{{"Id", 40.0F, true}, {"Name"}}};
  static constexpr std::array<std::string_view, 1> kTags{"new"};
  table.columns = kColumns;
  table.tags = kTags;
  table.weights = {0.1F, 0.9F};
  table.rows = {"A \"quoted\" row"};
  EXPECT_TRUE(testing::MatchesGolden("snippets/table.txt", Snippet(table)));

  BadgeProps badge;
  badge.text = "A long label that pushes the call past the wrap column";
  badge.tone = Tone::Danger;
  badge.maxWidth = 320.0F;
  badge.tooltip = "Waiting";
  EXPECT_TRUE(testing::MatchesGolden("snippets/badge_wrapped.txt", Snippet(badge)));
}

TEST(BuildCppSnippet, HonoursFunctionAndIdOptions) {
  BadgeProps props;
  props.filled = false;
  SnippetOptions no_id;
  no_id.function = "ui::StatusBadge";
  no_id.id = "";
  EXPECT_EQ(Snippet(props, no_id), "ui::StatusBadge({.filled = false});\n");
  SnippetOptions custom_id;
  custom_id.id = "##badge";
  EXPECT_EQ(Snippet(props, custom_id), "Badge(\"##badge\", {.filled = false});\n");
}

TEST(BuildCppSnippet, WrapsOneDesignatorPerLine) {
  BadgeProps props;
  props.filled = false;
  props.count = 5;
  SnippetOptions narrow;
  narrow.wrap_column = 20;
  EXPECT_EQ(Snippet(props, narrow),
            "Badge(\"##id\", {\n    .filled = false,\n    .count = 5,\n});\n");
}

TEST(DefaultFunctionName, DropsNamespacesAndThePropsSuffix) {
  EXPECT_EQ(DefaultFunctionName("demo::ui::StatusBadgeProps"), "StatusBadge");
  EXPECT_EQ(DefaultFunctionName("Gauge"), "Gauge");
  EXPECT_EQ(DefaultFunctionName("Props"), "Props");
}

}  // namespace
}  // namespace dsb::describe
