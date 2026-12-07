#include <array>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"

#include "support/expected_access.h"

namespace dsb {
namespace {

using dsb::testing::ValueOf;

Json Arguments() {
  return {
      {"story", "display-badge--default"},
      {"scale", 150},
      {"ratio", 0.5},
      {"update", true},
      {"modes", {"dark", "light"}},
      {"broken", {"dark", 7}},
  };
}

TEST(JsonObjectReader, ReadsPresentMembers) {
  const Json arguments = Arguments();
  const JsonObjectReader reader(arguments, "/params");
  EXPECT_EQ(ValueOf(reader.RequiredString("story")), "display-badge--default");
  EXPECT_EQ(ValueOf(reader.Int("scale", 100)), 150);
  EXPECT_DOUBLE_EQ(ValueOf(reader.Number("ratio", 0)), 0.5);
  EXPECT_DOUBLE_EQ(ValueOf(reader.Number("scale", 0)), 150.0);
  EXPECT_TRUE(ValueOf(reader.Bool("update", false)));
  EXPECT_EQ(ValueOf(reader.StringArray("modes")), (std::vector<std::string>{"dark", "light"}));
}

// JSON reads integers past what long long holds as unsigned: they stay too large for a range
// check to accept, instead of wrapping to a negative value.
TEST(JsonObjectReader, ReadsAnIntegerPastLongLongAsItsLargest) {
  const Json arguments = Json::parse(R"({"huge": 18446744073709551615, "low": -5})");
  const JsonObjectReader reader(arguments);
  EXPECT_EQ(ValueOf(reader.Int("huge", 0)), std::numeric_limits<long long>::max());
  EXPECT_EQ(ValueOf(reader.Int("low", 0)), -5);
}

TEST(JsonObjectReader, FallsBackForMissingMembers) {
  const Json arguments = Arguments();
  const JsonObjectReader reader(arguments);
  EXPECT_EQ(ValueOf(reader.String("mode", "dark")), "dark");
  EXPECT_EQ(ValueOf(reader.Int("frames", 3)), 3);
  EXPECT_FALSE(ValueOf(reader.Bool("verbose", false)));
  EXPECT_TRUE(ValueOf(reader.StringArray("kinds")).empty());
  EXPECT_FALSE(reader.Has("mode"));
  EXPECT_TRUE(reader.Has("story"));
}

TEST(JsonObjectReader, ReportsMissingRequiredMembers) {
  const Json arguments = Arguments();
  const JsonObjectReader reader(arguments, "/params");
  const Expected<std::string> mode = reader.RequiredString("mode");
  ASSERT_FALSE(mode);
  EXPECT_EQ(mode.error().message, "Missing required 'mode'");
  EXPECT_EQ(mode.error().context, "/params/mode");
}

TEST(JsonObjectReader, ReportsTypeMismatchesWithPointer) {
  const Json arguments = Arguments();
  const JsonObjectReader reader(arguments, "/params");
  const Expected<std::string> story = reader.String("scale", "");
  ASSERT_FALSE(story);
  EXPECT_EQ(story.error().message, "Expected a string for 'scale', got integer");
  EXPECT_EQ(story.error().context, "/params/scale");
  EXPECT_FALSE(reader.Int("ratio", 0));
  EXPECT_FALSE(reader.Bool("story", false));
}

TEST(JsonObjectReader, ReportsTheIndexOfABadArrayElement) {
  const Json arguments = Arguments();
  const JsonObjectReader reader(arguments);
  const auto modes = reader.StringArray("broken");
  ASSERT_FALSE(modes);
  EXPECT_EQ(modes.error().context, "/broken/1");
}

TEST(JsonObjectReader, RejectsUnknownKeysWithSuggestion) {
  const Json object = {{"stroy", "x"}};
  constexpr std::array<std::string_view, 3> kKnown{"story", "mode", "args"};
  const Expected<void> result = JsonObjectReader(object).RejectUnknownKeys(kKnown);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, "Unknown property 'stroy'; did you mean 'story'?");
  EXPECT_EQ(result.error().context, "/stroy");
}

TEST(JsonObjectReader, AcceptsOnlyKnownKeys) {
  constexpr std::array<std::string_view, 6> kKnown{"story",  "scale", "ratio",
                                                   "update", "modes", "broken"};
  const Json arguments = Arguments();
  EXPECT_TRUE(JsonObjectReader(arguments).RejectUnknownKeys(kKnown));
}

TEST(JsonObjectReader, RequireObjectRejectsOtherTypes) {
  const Json arguments = Arguments();
  EXPECT_TRUE(JsonObjectReader(arguments).RequireObject());
  const Json array = Json::array();
  const Expected<void> result = JsonObjectReader(array, "/args").RequireObject();
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, "Expected an object, got array");
  EXPECT_EQ(result.error().context, "/args");
}

TEST(JsonObjectReader, StrictReadsOnlyAnObjectOfKnownMembers) {
  constexpr std::array<std::string_view, 2> kKnown{"story", "mode"};
  const Json known = {{"story", "x"}};
  const Expected<JsonObjectReader> reader = JsonObjectReader::Strict(known, kKnown, "/params");
  ASSERT_TRUE(reader);
  EXPECT_EQ(reader->PointerTo("story"), "/params/story");
  const Json misspelt = {{"stroy", "x"}};
  const Expected<JsonObjectReader> unknown = JsonObjectReader::Strict(misspelt, kKnown, "/params");
  ASSERT_FALSE(unknown);
  EXPECT_EQ(unknown.error().context, "/params/stroy");
  const Json array = Json::array();
  const Expected<JsonObjectReader> other = JsonObjectReader::Strict(array, kKnown);
  ASSERT_FALSE(other);
  EXPECT_EQ(other.error().message, "Expected an object, got array");
}

}  // namespace
}  // namespace dsb
