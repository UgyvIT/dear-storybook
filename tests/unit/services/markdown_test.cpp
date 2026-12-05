#include "markdown.h"

#include <gtest/gtest.h>

namespace dsb::services::markdown {
namespace {

TEST(MarkdownCode, WrapsTextInBackticks) {
  EXPECT_EQ(Code("float"), "`float`");
  EXPECT_EQ(Code(""), "");
}

TEST(MarkdownCode, OutnumbersBackticksInTheText) {
  EXPECT_EQ(Code("a`b"), "``a`b``");
  EXPECT_EQ(Code("`x`"), "`` `x` ``");  // padded so the fence stays separate
}

TEST(MarkdownCodeBlock, FencesCodeWithALanguage) {
  EXPECT_EQ(CodeBlock("cpp", "Badge(\"##id\", {});\n"), "```cpp\nBadge(\"##id\", {});\n```\n");
  EXPECT_EQ(CodeBlock("", "x"), "```\nx\n```\n");  // a final newline is added
}

TEST(MarkdownCodeBlock, LengthensTheFenceForFencesInTheCode) {
  EXPECT_EQ(CodeBlock("md", "```\n"), "````md\n```\n````\n");
}

TEST(MarkdownCell, EscapesPipesAndJoinsLines) {
  EXPECT_EQ(Cell("a | b"), "a \\| b");
  EXPECT_EQ(Cell("first\r\nsecond"), "first second");
}

}  // namespace
}  // namespace dsb::services::markdown
