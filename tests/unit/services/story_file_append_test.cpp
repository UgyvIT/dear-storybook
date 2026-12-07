#include "story_file_append.h"

#include <gtest/gtest.h>

namespace dsb::services {
namespace {

constexpr const char* kBlock = "// dsb:saved-story badge--waiting\nint x;\n";

TEST(HasSavedStory, FindsTheMarkerLine) {
  EXPECT_TRUE(HasSavedStory("a\n// dsb:saved-story badge--waiting\nb\n", "badge--waiting"));
  EXPECT_TRUE(HasSavedStory("// dsb:saved-story badge--waiting", "badge--waiting"));
}

TEST(HasSavedStory, ToleratesSurroundingWhitespaceAndCrlf) {
  EXPECT_TRUE(
      HasSavedStory("a\r\n  // dsb:saved-story badge--waiting \r\nb\r\n", "badge--waiting"));
}

TEST(HasSavedStory, MatchesOnlyTheWholeId) {
  EXPECT_FALSE(HasSavedStory("// dsb:saved-story badge--waiting-2\n", "badge--waiting"));
  EXPECT_FALSE(HasSavedStory("// dsb:saved-story badge--wait\n", "badge--waiting"));
  EXPECT_FALSE(HasSavedStory("int y;  // dsb:saved-story badge--waiting\n", "badge--waiting"));
  EXPECT_FALSE(HasSavedStory("", "badge--waiting"));
}

// The variable a saved story is declared as is taken only as a whole identifier: the same
// letters at the start or the end of a longer name belong to another.
TEST(HasIdentifier, MatchesOnlyAWholeIdentifier) {
  EXPECT_TRUE(HasIdentifier("auto kWaiting = 1;", "kWaiting"));
  EXPECT_TRUE(HasIdentifier("kWaiting", "kWaiting"));
  EXPECT_TRUE(HasIdentifier("auto kWaiting2 = 1;\nauto kWaiting = 2;", "kWaiting"));
  EXPECT_FALSE(HasIdentifier("auto kWaiting2 = 1;", "kWaiting"));
  EXPECT_FALSE(HasIdentifier("auto xkWaiting = 1;", "kWaiting"));
  EXPECT_FALSE(HasIdentifier("auto k_Waiting = 1;", "kWaiting"));
  EXPECT_FALSE(HasIdentifier("", "kWaiting"));
}

TEST(AppendBlock, SeparatesTheBlockWithABlankLine) {
  EXPECT_EQ(AppendBlock("int a;\n", kBlock),
            "int a;\n\n// dsb:saved-story badge--waiting\nint x;\n");
}

TEST(AppendBlock, AddsAMissingFinalNewlineFirst) {
  EXPECT_EQ(AppendBlock("int a;", kBlock), "int a;\n\n// dsb:saved-story badge--waiting\nint x;\n");
}

TEST(AppendBlock, WritesOnlyTheBlockIntoAnEmptyFile) {
  EXPECT_EQ(AppendBlock("", kBlock), kBlock);
}

TEST(AppendBlock, KeepsCrlfLineEnds) {
  EXPECT_EQ(AppendBlock("int a;\r\nint b;\r\n", kBlock),
            "int a;\r\nint b;\r\n\r\n// dsb:saved-story badge--waiting\r\nint x;\r\n");
  EXPECT_EQ(AppendBlock("int a;\r\nint b;", kBlock),
            "int a;\r\nint b;\r\n\r\n// dsb:saved-story badge--waiting\r\nint x;\r\n");
}

TEST(AppendBlock, JudgesTheLineEndsByTheFirstLine) {
  EXPECT_EQ(AppendBlock("int a;\nint b;\r\n", kBlock),
            "int a;\nint b;\r\n\n// dsb:saved-story badge--waiting\nint x;\n");
}

}  // namespace
}  // namespace dsb::services
