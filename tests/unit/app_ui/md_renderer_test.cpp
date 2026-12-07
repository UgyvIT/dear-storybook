#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "markdown/md_document.h"
#include "markdown/md_entities.h"
#include "markdown/md_parser.h"

namespace dsb::app_ui {
namespace {

using Kind = MdBlockKind;

std::vector<Kind> Kinds(const MdDocument& document) {
  std::vector<Kind> kinds;
  kinds.reserve(document.blocks.size());
  for (const MdBlock& block : document.blocks) {
    kinds.push_back(block.kind);
  }
  return kinds;
}

// The text of `spans` without their styles.
std::string Plain(const std::vector<MdSpan>& spans) {
  std::string text;
  for (const MdSpan& span : spans) {
    text += span.text;
  }
  return text;
}

// What a component's doc comment typically holds, one of each block.
std::string_view SampleDocument() {
  return "# Status badge\n"
         "\n"
         "Shows the **state** of an *order*.\n"
         "\n"
         "## Usage\n"
         "\n"
         "1. Pick a tone\n"
         "2. Keep the text short\n"
         "   - one word is best\n"
         "\n"
         "> Never rely on colour alone.\n"
         "\n"
         "```cpp\n"
         "StatusBadge(\"##id\", {});\n"
         "```\n"
         "\n"
         "---\n"
         "\n"
         "| Prop | Type |\n"
         "| --- | --- |\n"
         "| `text` | string |\n";
}

TEST(ParseMarkdown, FlattensASampleDocumentIntoBlocks) {
  const MdDocument document = ParseMarkdown(SampleDocument());
  ASSERT_EQ(Kinds(document),
            (std::vector{Kind::kHeading, Kind::kParagraph, Kind::kHeading, Kind::kListItem,
                         Kind::kListItem, Kind::kListItem, Kind::kParagraph, Kind::kCode,
                         Kind::kRule, Kind::kTable}));
  const std::vector<MdBlock>& b = document.blocks;
  EXPECT_EQ(b[0].level, 1);
  EXPECT_EQ(Plain(b[0].spans), "Status badge");
  EXPECT_EQ(Plain(b[1].spans), "Shows the state of an order.");
  EXPECT_EQ(b[2].level, 2);
  EXPECT_EQ(b[3].number, 1U);
  EXPECT_EQ(b[3].list_depth, 1);
  EXPECT_EQ(Plain(b[4].spans), "Keep the text short");
  EXPECT_EQ(b[4].number, 2U);
  EXPECT_EQ(b[5].list_depth, 2);
  EXPECT_EQ(b[5].number, std::nullopt) << "a bullet inside a numbered list";
  EXPECT_EQ(b[6].quote_depth, 1);
  EXPECT_EQ(b[6].list_depth, 0);
  EXPECT_EQ(b[7].language, "cpp");
  EXPECT_EQ(b[7].code, "StatusBadge(\"##id\", {});");
  ASSERT_EQ(b[9].rows.size(), 2U);
  ASSERT_EQ(b[9].rows[0].size(), 2U);
  ASSERT_EQ(b[9].rows[1].size(), 2U);
  EXPECT_EQ(b[9].header_rows, 1);
  EXPECT_EQ(Plain(b[9].rows[0][1]), "Type");
  ASSERT_EQ(Plain(b[9].rows[1][0]), "text");
  EXPECT_TRUE(b[9].rows[1][0].front().style.code);
}

TEST(ParseMarkdown, KeepsInlineStylesAsRuns) {
  const MdDocument document =
      ParseMarkdown("Plain **strong *both*** `code` ~~gone~~ [link](https://example.com/a).");
  ASSERT_EQ(document.blocks.size(), 1U);
  const std::vector<MdSpan> expected{
      {.text = "Plain "},
      {.text = "strong ", .style = {.strong = true}},
      {.text = "both", .style = {.strong = true, .emphasis = true}},
      {.text = " "},
      {.text = "code", .style = {.code = true}},
      {.text = " "},
      {.text = "gone", .style = {.strikethrough = true}},
      {.text = " "},
      {.text = "link", .href = "https://example.com/a"},
      {.text = "."},
  };
  EXPECT_EQ(document.blocks[0].spans, expected);
}

TEST(ParseMarkdown, TurnsBareUrlsIntoLinks) {
  const MdDocument document = ParseMarkdown("See https://example.com for more.");
  ASSERT_EQ(document.blocks.size(), 1U);
  ASSERT_EQ(document.blocks[0].spans.size(), 3U);
  EXPECT_EQ(document.blocks[0].spans[1].href, "https://example.com");
  EXPECT_EQ(document.blocks[0].spans[1].text, "https://example.com");
}

TEST(ParseMarkdown, MakesHardBreaksLineEndsAndSoftBreaksSpaces) {
  const MdDocument document = ParseMarkdown("one\ntwo  \nthree\\\nfour");
  ASSERT_EQ(document.blocks.size(), 1U);
  EXPECT_EQ(Plain(document.blocks[0].spans), "one two\nthree\nfour");
}

TEST(ParseMarkdown, PutsTheFirstParagraphOfALooseItemOnTheItem) {
  const MdDocument document = ParseMarkdown("- first\n\n  more of it\n\n- second\n");
  ASSERT_EQ(Kinds(document), (std::vector{Kind::kListItem, Kind::kParagraph, Kind::kListItem}));
  EXPECT_EQ(Plain(document.blocks[0].spans), "first");
  EXPECT_EQ(Plain(document.blocks[1].spans), "more of it");
  EXPECT_EQ(document.blocks[1].list_depth, 1) << "indented under its item";
  EXPECT_EQ(Plain(document.blocks[2].spans), "second");
}

TEST(ParseMarkdown, NumbersOrderedItemsFromTheListsStart) {
  const MdDocument document = ParseMarkdown("3. three\n4. four\n");
  ASSERT_EQ(document.blocks.size(), 2U);
  EXPECT_EQ(document.blocks[0].number, 3U);
  EXPECT_EQ(document.blocks[1].number, 4U);
}

TEST(ParseMarkdown, ReadsIndentedCodeWithoutALanguage) {
  const MdDocument document = ParseMarkdown("Text\n\n    int x = 1;\n    int y = 2;\n");
  ASSERT_EQ(Kinds(document), (std::vector{Kind::kParagraph, Kind::kCode}));
  EXPECT_EQ(document.blocks[1].code, "int x = 1;\nint y = 2;");
  EXPECT_EQ(document.blocks[1].language, "");
}

TEST(ParseMarkdown, ReadsTheLanguageOfAFenceWithoutTheRestOfItsInfo) {
  const MdDocument document = ParseMarkdown("```c++ title=\"x\"\na\n```\n");
  ASSERT_EQ(document.blocks.size(), 1U);
  EXPECT_EQ(document.blocks[0].language, "c++");
  EXPECT_EQ(document.blocks[0].code, "a");
}

TEST(ParseMarkdown, NestsQuotesAndHeadingsInsideThem) {
  const MdDocument document = ParseMarkdown("> ## Note\n> > deeper\n");
  ASSERT_EQ(Kinds(document), (std::vector{Kind::kHeading, Kind::kParagraph}));
  EXPECT_EQ(document.blocks[0].quote_depth, 1);
  EXPECT_EQ(document.blocks[1].quote_depth, 2);
}

// A blank line ends a quote: the next ">" starts another, whose bar does not join the last one's.
TEST(ParseMarkdown, TellsTwoQuotesFromOneQuoteOfTwoParagraphs) {
  const MdDocument document = ParseMarkdown("> a\n>\n> b\n\n> c\n>\n> > d\n\ne\n\n> f\n");
  ASSERT_EQ(document.blocks.size(), 6U);
  std::vector<int> shared(document.blocks.size());
  std::ranges::transform(document.blocks, shared.begin(),
                         [](const MdBlock& block) { return block.shared_quotes; });
  EXPECT_EQ(shared, (std::vector{0, 1, 0, 1, 0, 0}));
}

TEST(ParseMarkdown, ShowsRawHtmlAndImagesAsText) {
  const MdDocument document = ParseMarkdown("<b>bold</b> ![a badge](badge.png)");
  ASSERT_EQ(document.blocks.size(), 1U);
  EXPECT_EQ(Plain(document.blocks[0].spans), "<b>bold</b> a badge");
}

TEST(ParseMarkdown, DecodesCharacterReferences) {
  const MdDocument document = ParseMarkdown("a &amp; b &#169; &unknown; [x](a?b&amp;c)");
  ASSERT_EQ(document.blocks.size(), 1U);
  const std::vector<MdSpan>& spans = document.blocks[0].spans;
  EXPECT_EQ(Plain(spans), "a & b \xC2\xA9 &unknown; x");
  EXPECT_EQ(spans.back().href, "a?b&c");
}

// A NUL byte stands for U+FFFD, in the text and in a link's target alike.
TEST(ParseMarkdown, ReplacesNulCharacters) {
  constexpr std::string_view kReplacement = "\xEF\xBF\xBD";
  const MdDocument document = ParseMarkdown(std::string_view("a\0b [x](<c\0d>)", 14));
  ASSERT_EQ(document.blocks.size(), 1U);
  const std::vector<MdSpan>& spans = document.blocks[0].spans;
  EXPECT_EQ(Plain(spans), "a" + std::string(kReplacement) + "b x");
  EXPECT_EQ(spans.back().href, "c" + std::string(kReplacement) + "d");
}

TEST(ParseMarkdown, GivesAnEmptyDocumentForBlankText) {
  EXPECT_TRUE(ParseMarkdown("").blocks.empty());
  EXPECT_TRUE(ParseMarkdown("  \n\n").blocks.empty());
}

TEST(DecodeEntity, DecodesNumericAndCommonNamedReferences) {
  EXPECT_EQ(DecodeEntity("&lt;"), "<");
  EXPECT_EQ(DecodeEntity("&mdash;"), "\xE2\x80\x94");
  EXPECT_EQ(DecodeEntity("&#65;"), "A");
  EXPECT_EQ(DecodeEntity("&#x41;"), "A");
  EXPECT_EQ(DecodeEntity("&#X2192;"), "\xE2\x86\x92");
}

TEST(DecodeEntity, ReplacesReferencesToNoCharacter) {
  const std::string replacement = "\xEF\xBF\xBD";
  EXPECT_EQ(DecodeEntity("&#0;"), replacement);
  EXPECT_EQ(DecodeEntity("&#xD800;"), replacement);
  EXPECT_EQ(DecodeEntity("&#x110000;"), replacement);
  EXPECT_EQ(DecodeEntity("&#99999999999;"), replacement);
}

TEST(DecodeEntity, KeepsWhatItDoesNotKnow) {
  EXPECT_EQ(DecodeEntity("&frobnicate;"), "&frobnicate;");
  EXPECT_EQ(DecodeEntity("&#zz;"), "&#zz;");
  EXPECT_EQ(DecodeEntity("&amp"), "&amp");
}

}  // namespace
}  // namespace dsb::app_ui
