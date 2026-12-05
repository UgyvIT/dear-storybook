#include "panels/feed.h"

#include <span>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

bool Keep(char /*entry*/) {
  return true;
}

bool Same(char a, char b) {
  return a == b;
}

std::vector<FeedRow> Rows(std::string_view entries) {
  return FeedRows(std::span<const char>(entries), Keep, Same);
}

TEST(FeedRows, GroupsConsecutiveRepeatsNewestFirst) {
  EXPECT_EQ(Rows("aabbba"),
            (std::vector<FeedRow>{
                {.newest = 5, .count = 1}, {.newest = 4, .count = 3}, {.newest = 1, .count = 2}}));
  EXPECT_EQ(Rows("aba"),
            (std::vector<FeedRow>{
                {.newest = 2, .count = 1}, {.newest = 1, .count = 1}, {.newest = 0, .count = 1}}));
  EXPECT_TRUE(Rows("").empty());
}

TEST(FeedRows, JoinsTheEntriesAroundOnesItSkips) {
  const std::string_view entries = "a-a-b";
  const std::vector<FeedRow> rows =
      FeedRows(std::span<const char>(entries), [](char entry) { return entry != '-'; }, Same);
  EXPECT_EQ(rows, (std::vector<FeedRow>{{.newest = 4, .count = 1}, {.newest = 2, .count = 2}}));
}

TEST(RepeatLabel, CountsOnlyRepeats) {
  EXPECT_EQ(RepeatLabel(1), "");
  EXPECT_EQ(RepeatLabel(2), "×2");
  EXPECT_EQ(RepeatLabel(120), "×120");
}

TEST(FitToWidth, CutsTheFirstLineToTheWidth) {
  UiHarness ui;
  std::string fits;
  std::string cut;
  std::string lines;
  ui.Frames(
      [&] {
        const float wide = ImGui::CalcTextSize(R"({"value":42})").x;
        fits = FitToWidth(R"({"value":42})", wide);
        cut = FitToWidth(R"({"value":42,"label":"long"})", wide);
        EXPECT_LE(ImGui::CalcTextSize(cut.c_str()).x, wide);
        lines = FitToWidth("first\nsecond", wide);
      },
      1);
  EXPECT_EQ(fits, R"({"value":42})");
  EXPECT_TRUE(cut.starts_with(R"({"value":)"));
  EXPECT_TRUE(cut.ends_with("…"));
  EXPECT_EQ(lines, "first…");  // a later line counts as cut, too
}

}  // namespace
}  // namespace dsb::app_ui
