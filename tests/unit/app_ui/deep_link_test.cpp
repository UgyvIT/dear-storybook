#include "deep_link.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

namespace dsb::app_ui {
namespace {

using Words = std::vector<std::string>;

// Splits a command line the way a POSIX shell does for the quoting FormatCliLink uses: words
// separated by spaces, '...' quoting everything up to the next quote, and a backslash outside
// quotes taking the next character literally.
Words ShellWords(std::string_view line) {
  Words words(1);
  bool quoted = false;
  for (std::size_t i = 0; i < line.size(); ++i) {
    const char c = line[i];
    if (quoted) {
      quoted = c != '\'';
      if (quoted) {
        words.back() += c;
      }
    } else if (c == '\'') {
      quoted = true;
    } else if (c == '\\' && i + 1 < line.size()) {
      words.back() += line[++i];
    } else if (c == ' ') {
      words.emplace_back();
    } else {
      words.back() += c;
    }
  }
  return words;
}

DeepLink Awkward() {
  return DeepLink{.story = "a b&c=d%e+f'g",
                  .mode = "theme=light, compact",
                  .args = {{"text", "Grüße \"quoted\" & 100% = 'ok'"}, {"tags", {"✓", "日本"}}}};
}

void ExpectSameLink(const DeepLink& actual, const DeepLink& expected) {
  EXPECT_EQ(actual.story, expected.story);
  EXPECT_EQ(actual.mode, expected.mode);
  EXPECT_EQ(actual.args, expected.args);
}

TEST(FormatCliLink, WritesTheGuiCommand) {
  const DeepLink link{
      .story = "display-status-badge--warning", .mode = "light,compact", .args = {{"text", "Hi"}}};
  EXPECT_EQ(FormatCliLink(link, "demo_storybook"),
            R"(demo_storybook gui --story display-status-badge--warning --mode 'light,compact' )"
            R"(--args '{"text":"Hi"}')");
}

TEST(FormatCliLink, LeavesOutEmptyParts) {
  EXPECT_EQ(FormatCliLink(DeepLink{}, "demo_storybook"), "demo_storybook gui");
  EXPECT_EQ(FormatCliLink(DeepLink{.mode = "dark"}, "demo_storybook"),
            "demo_storybook gui --mode dark");
}

TEST(FormatCliLink, QuotesQuotesAndProgramPaths) {
  const DeepLink link{.args = {{"text", "It's"}}};
  EXPECT_EQ(FormatCliLink(link, "/opt/my apps/demo"),
            R"('/opt/my apps/demo' gui --args '{"text":"It'\''s"}')");
}

TEST(FormatCliLink, SurvivesShellWordSplitting) {
  const DeepLink link = Awkward();
  EXPECT_EQ(ShellWords(FormatCliLink(link, "~/demo storybook")),
            (Words{"~/demo storybook", "gui", "--story", link.story, "--mode", link.mode, "--args",
                   DumpJson(link.args)}));
}

TEST(FormatUrlQuery, WritesEncodedParameters) {
  const DeepLink link{.story = "display-status-badge--warning",
                      .mode = "light,compact",
                      .args = {{"text", "Hi there"}}};
  EXPECT_EQ(FormatUrlQuery(link),
            "?story=display-status-badge--warning&mode=light,compact"
            "&args=%7B%22text%22:%22Hi%20there%22%7D");
}

TEST(FormatUrlQuery, IsEmptyForAnEmptyLink) {
  EXPECT_EQ(FormatUrlQuery(DeepLink{}), "");
  EXPECT_EQ(FormatUrlQuery(DeepLink{.story = "x"}), "?story=x");
}

TEST(FormatLink, IsACommandNativelyAndAUrlInAWebPage) {
  const DeepLink link{.story = "layout-card--default", .mode = "light"};
  EXPECT_EQ(FormatLink(link, {.program = "demo_storybook"}),
            "demo_storybook gui --story layout-card--default --mode light");
  EXPECT_EQ(FormatLink(link, {.program = "demo_storybook",
                              .page_address = "https://example.com/demo_storybook.html"}),
            "https://example.com/demo_storybook.html?story=layout-card--default&mode=light");
}

TEST(ParseUrlQuery, RoundTripsAwkwardValues) {
  const DeepLink link = Awkward();
  const Expected<DeepLink> parsed = ParseUrlQuery(FormatUrlQuery(link));
  ASSERT_TRUE(parsed.has_value()) << parsed.error().ToString();
  ExpectSameLink(*parsed, link);
}

TEST(ParseUrlQuery, RoundTripsAnEmptyLink) {
  const Expected<DeepLink> parsed = ParseUrlQuery(FormatUrlQuery(DeepLink{}));
  ASSERT_TRUE(parsed.has_value()) << parsed.error().ToString();
  ExpectSameLink(*parsed, DeepLink{});
}

TEST(ParseUrlQuery, ToleratesWhatBrowsersHandOver) {
  const Expected<DeepLink> parsed =
      ParseUrlQuery("story=a+b&&utm_source=chat&mode=dark%2ccompact&flag&args=");
  ASSERT_TRUE(parsed.has_value()) << parsed.error().ToString();
  ExpectSameLink(*parsed, DeepLink{.story = "a b", .mode = "dark,compact"});
}

TEST(ParseUrlQuery, IgnoresUnknownKeysEvenWithBadValues) {
  const Expected<DeepLink> parsed = ParseUrlQuery("?ref=%zz&story=x");
  ASSERT_TRUE(parsed.has_value()) << parsed.error().ToString();
  EXPECT_EQ(parsed->story, "x");
}

void ExpectInvalid(std::string_view query, std::string_view key, std::string_view words) {
  const Expected<DeepLink> parsed = ParseUrlQuery(query);
  ASSERT_FALSE(parsed.has_value()) << query;
  EXPECT_EQ(parsed.error().code, ErrorCode::kInvalidArgument) << query;
  EXPECT_EQ(parsed.error().context, key) << query;
  EXPECT_NE(parsed.error().message.find(words), std::string::npos) << parsed.error().message;
}

TEST(ParseUrlQuery, RejectsBadPercentEscapes) {
  ExpectInvalid("?story=%zz", "story", "'%zz'");
  ExpectInvalid("?mode=dark%2", "mode", "'%2'");
  ExpectInvalid("?story=ab%", "story", "'%'");
}

TEST(ParseUrlQuery, RejectsTextThatIsNotUtf8) {
  ExpectInvalid("?mode=%FF", "mode", "UTF-8");
}

TEST(ParseUrlQuery, RejectsArgsThatAreNoJsonObject) {
  ExpectInvalid("?args=%5B1%5D", "args", "JSON object, got array");
  ExpectInvalid("?args=%7Bbroken", "args", "not valid JSON");
}

}  // namespace
}  // namespace dsb::app_ui
