#include "markdown/inline_layout.h"

#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/utf8.h"

#include "markdown/md_document.h"

namespace dsb::app_ui {
namespace {

// Ten pixels a character, whatever the style: easy to reckon with.
float FakeMeasure(std::string_view text, const MdSpan& /*span*/) {
  return 10.0F * static_cast<float>(utf8::CountCodePoints(text));
}

std::vector<InlineLine> Layout(const std::vector<MdSpan>& spans, float max_width,
                               float code_padding = 0.0F) {
  return LayoutInline(spans, {.max_width = max_width, .code_padding = code_padding}, FakeMeasure);
}

// The text of each line, from its runs.
std::vector<std::string> Texts(const std::vector<MdSpan>& spans,
                               const std::vector<InlineLine>& lines) {
  std::vector<std::string> texts;
  texts.reserve(lines.size());
  for (const InlineLine& line : lines) {
    std::string text;
    for (const PlacedRun& run : line.runs) {
      text += spans.at(run.span).text.substr(run.begin, run.length);
    }
    texts.push_back(text);
  }
  return texts;
}

TEST(LayoutInline, KeepsTextThatFitsOnOneLineAsOneRun) {
  const std::vector<MdSpan> spans{{.text = "hello world"}};
  const std::vector<InlineLine> lines = Layout(spans, 200.0F);
  ASSERT_EQ(lines.size(), 1U);
  EXPECT_EQ(lines[0].runs,
            (std::vector<PlacedRun>{{.span = 0, .begin = 0, .length = 11, .width = 110.0F}}));
  EXPECT_FLOAT_EQ(lines[0].width, 110.0F);
}

TEST(LayoutInline, BreaksAtSpacesAndDropsThem) {
  const std::vector<MdSpan> spans{{.text = "aaa bbb ccc"}};
  const std::vector<InlineLine> lines = Layout(spans, 75.0F);
  ASSERT_EQ(Texts(spans, lines), (std::vector<std::string>{"aaa bbb", "ccc"}));
  EXPECT_FLOAT_EQ(lines[0].width, 70.0F);
  EXPECT_FLOAT_EQ(lines[1].runs[0].x, 0.0F);
}

TEST(LayoutInline, DropsSpacesAtTheStartAndDoesNotCountThemAtTheEnd) {
  const std::vector<MdSpan> spans{{.text = "  aa  "}};
  const std::vector<InlineLine> lines = Layout(spans, 100.0F);
  ASSERT_EQ(lines.size(), 1U);
  EXPECT_EQ(Texts(spans, lines), (std::vector<std::string>{"aa"}));
  EXPECT_FLOAT_EQ(lines[0].width, 20.0F);
}

TEST(LayoutInline, NeverBreaksAWordThatRunsAcrossSpans) {
  const std::vector<MdSpan> spans{
      {.text = "aaa "}, {.text = "bold", .style = {.strong = true}}, {.text = ", c"}};
  // "aaa bold," is 90 wide: the comma goes along with "bold" to the next line.
  const std::vector<InlineLine> lines = Layout(spans, 85.0F);
  ASSERT_EQ(Texts(spans, lines), (std::vector<std::string>{"aaa", "bold, c"}));
  ASSERT_EQ(lines[1].runs.size(), 2U);
  EXPECT_EQ(lines[1].runs[0].span, 1U);
  EXPECT_FLOAT_EQ(lines[1].runs[1].x, 40.0F);
}

TEST(LayoutInline, StartsANewLineAtEveryHardBreak) {
  const std::vector<MdSpan> spans{{.text = "one\ntwo\n\nfour"}};
  EXPECT_EQ(Texts(spans, Layout(spans, 500.0F)),
            (std::vector<std::string>{"one", "two", "", "four"}));
}

TEST(LayoutInline, BreaksAWordWiderThanTheLineBetweenCharacters) {
  const std::vector<MdSpan> spans{{.text = "ab abcdefghij"}};
  const std::vector<InlineLine> lines = Layout(spans, 35.0F);
  EXPECT_EQ(Texts(spans, lines), (std::vector<std::string>{"ab", "abc", "def", "ghi", "j"}));
}

// A word wider than the line, across two spans: where its first span leaves no room for a
// character of the second, that one starts the next line rather than overflow this one.
TEST(LayoutInline, BreaksAWordWiderThanTheLineWhereItsSpansMeet) {
  const std::vector<MdSpan> spans{{.text = "abc"}, {.text = "defg", .style = {.strong = true}}};
  const std::vector<InlineLine> lines = Layout(spans, 35.0F);
  EXPECT_EQ(Texts(spans, lines), (std::vector<std::string>{"abc", "def", "g"}));
  for (const InlineLine& line : lines) {
    EXPECT_LE(line.width, 35.0F);
  }
}

TEST(LayoutInline, BreaksBetweenCharactersNotInsideThem) {
  // Three two-byte characters, at most two to a line.
  const std::vector<MdSpan> spans{{.text = "\xC3\xA9\xC3\xA9\xC3\xA9"}};
  const std::vector<InlineLine> lines = Layout(spans, 25.0F);
  ASSERT_EQ(lines.size(), 2U);
  EXPECT_EQ(lines[0].runs[0].length, 4U);
  EXPECT_EQ(lines[1].runs[0].length, 2U);
}

TEST(LayoutInline, PlacesACharacterWiderThanTheLineOnALineOfItsOwn) {
  const std::vector<MdSpan> spans{{.text = "abc"}};
  EXPECT_EQ(Texts(spans, Layout(spans, 5.0F)), (std::vector<std::string>{"a", "b", "c"}));
}

TEST(LayoutInline, KeepsRoomForTheChipAroundInlineCode) {
  const std::vector<MdSpan> spans{
      {.text = "a "}, {.text = "b c", .style = {.code = true}}, {.text = " d"}};
  const std::vector<InlineLine> lines = Layout(spans, 500.0F, 4.0F);
  ASSERT_EQ(lines.size(), 1U);
  ASSERT_EQ(lines[0].runs.size(), 3U);
  // "a " is 20 wide, the chip's padding comes before the code and after it, not between its
  // words.
  EXPECT_EQ(lines[0].runs[1],
            (PlacedRun{.span = 1, .begin = 0, .length = 3, .x = 24.0F, .width = 30.0F}));
  EXPECT_FLOAT_EQ(lines[0].runs[2].x, 58.0F);
  EXPECT_FLOAT_EQ(lines[0].width, 78.0F);
}

TEST(LayoutInline, CountsTheChipsPaddingWhenBreaking) {
  const std::vector<MdSpan> spans{{.text = "aaaa "}, {.text = "bb", .style = {.code = true}}};
  // 40 + space 10 + padded code 4 + 20 + 4 = 78: too wide for 75.
  const std::vector<InlineLine> lines = Layout(spans, 75.0F, 4.0F);
  ASSERT_EQ(Texts(spans, lines), (std::vector<std::string>{"aaaa", "bb"}));
  EXPECT_FLOAT_EQ(lines[1].runs[0].x, 4.0F);
}

TEST(LayoutInline, GivesNoLinesForNoText) {
  EXPECT_TRUE(Layout({}, 100.0F).empty());
  EXPECT_TRUE(Layout({{.text = "   "}}, 100.0F).empty());
}

}  // namespace
}  // namespace dsb::app_ui
