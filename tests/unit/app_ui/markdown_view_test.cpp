#include "markdown/markdown_view.h"

#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

// One of every block and inline style a component's docs are likely to hold.
std::string_view SampleDocs() {
  return "# Status badge\n"
         "\n"
         "Shows the **state** of an *order* at a glance. Pair the `tone` with a short `text`, "
         "and never rely on colour alone. The [design notes](https://example.com/badges) have "
         "the ~~old~~ current guidance.\n"
         "\n"
         "## When to use\n"
         "\n"
         "- Order and delivery states in tables\n"
         "- Counts next to navigation items\n"
         "  - at most two digits\n"
         "    - never a fraction\n"
         "- Not for actions: use a **button**\n"
         "\n"
         "### Steps\n"
         "\n"
         "1. Pick a `Tone` that matches the meaning\n"
         "2. Keep the text to one or two words\n"
         "3. Set `maxWidth` when space is tight\n"
         "\n"
         "#### Tip\n"
         "\n"
         "> Colour is a hint; the text is the message.\n"
         "\n"
         "```cpp\n"
         "StatusBadge(\"##id\", {.text = \"Waiting\", .tone = Tone::Warning});\n"
         "```\n"
         "\n"
         "```sh\n"
         "demo_storybook shot display-status-badge--warning\n"
         "```\n"
         "\n"
         "---\n"
         "\n"
         "| Tone | Use for |\n"
         "| --- | --- |\n"
         "| `Info` | Neutral progress |\n"
         "| `Warning` | Needs attention soon |\n";
}

TEST(MarkdownView, ParsesOnlyWhenTheTextChanges) {
  MarkdownView view;
  EXPECT_TRUE(view.Empty());
  view.SetSource("# Title\n\nBody");
  ASSERT_EQ(view.Document().blocks.size(), 2U);
  const MdBlock* parsed = view.Document().blocks.data();
  view.SetSource("# Title\n\nBody");
  EXPECT_EQ(view.Document().blocks.data(), parsed) << "the same text is not parsed again";
  view.SetSource("Other");
  EXPECT_EQ(view.Document().blocks.size(), 1U);
  EXPECT_EQ(view.Source(), "Other");
}

TEST(MarkdownView, ColoursCppFencesByTheirUsualNames) {
  for (const std::string_view name : {"cpp", "C++", "cxx", "c", "h", "hpp"}) {
    EXPECT_TRUE(IsCppLanguage(name)) << name;
  }
  for (const std::string_view name : {"", "json", "python", "cppx"}) {
    EXPECT_FALSE(IsCppLanguage(name)) << name;
  }
}

TEST(MarkdownView, ShowsALinksTargetWhenTheMouseIsOverIt) {
  UiHarness ui(ChromeTheme::kDark, 320, 120);
  MarkdownView view;
  view.SetSource("[Design notes](https://example.com/badges)");
  dsb::testing::ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                                      view.Draw(ui.Get(), ImGui::GetContentRegionAvail().x);
                                    }));
  input.Frames(2);
  // The link is the first line of the panel, inside its 12 px padding.
  input.MoveMouse(ImVec2(30.0F, 22.0F));
  input.Frames(60);  // past the tooltip delay
  EXPECT_EQ(ImGui::GetMouseCursor(), ImGuiMouseCursor_Hand);
  const ImGuiWindow* tooltip = ImGui::FindWindowByName("##Tooltip_00");
  ASSERT_NE(tooltip, nullptr);
  EXPECT_TRUE(tooltip->Active);
}

// What the system was asked to open, in place of the platform's shell.
std::vector<std::string>& Opened() {
  static std::vector<std::string> opened;
  return opened;
}

bool RecordOpened(ImGuiContext* /*context*/, const char* url) {
  Opened().emplace_back(url);
  return true;
}

// A click on a link with `href`; what it opened, if anything.
std::vector<std::string> ClickLink(std::string_view href) {
  UiHarness ui(ChromeTheme::kDark, 320, 120);
  ImGui::GetPlatformIO().Platform_OpenInShellFn = &RecordOpened;
  Opened().clear();
  MarkdownView view;
  view.SetSource("[Design notes](" + std::string(href) + ")");
  dsb::testing::ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                                      view.Draw(ui.Get(), ImGui::GetContentRegionAvail().x);
                                    }));
  input.Frames(2);
  input.Click(ImVec2(30.0F, 22.0F));  // the link, as in the test above
  return Opened();
}

// A docs page is written by whoever wrote the component: only web and mail links leave it.
TEST(MarkdownView, OpensWebAndMailLinksOnly) {
  using Urls = std::vector<std::string>;
  EXPECT_EQ(ClickLink("https://example.com/a"), Urls{"https://example.com/a"});
  EXPECT_EQ(ClickLink("http://example.com/b"), Urls{"http://example.com/b"});
  EXPECT_EQ(ClickLink("mailto:team@example.com"), Urls{"mailto:team@example.com"});
  EXPECT_EQ(ClickLink("www.example.com"), Urls{"https://www.example.com"});
  for (const std::string_view href :
       {"file:///etc/passwd", "javascript:alert(1)", "../docs/badge.md", "ftp://example.com"}) {
    EXPECT_EQ(ClickLink(href), Urls{}) << href;
  }
}

// The scrolling box a table that does not fit sits in, if any.
const ImGuiWindow* TableBox() {
  for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
    if (window->WasActive
        && std::string_view(window->Name).find("##table-scroll") != std::string_view::npos) {
      return window;
    }
  }
  return nullptr;
}

TEST(MarkdownView, ATableTooWideForThePageScrollsAloneAndBreaksNoWord) {
  UiHarness ui(ChromeTheme::kDark, 360, 400);
  MarkdownView view;
  view.SetSource(
      "A paragraph around the table.\n"
      "\n"
      "| Prop | Type | Default |\n"
      "| --- | --- | --- |\n"
      "| `maxWidth` | `std::string_view` | `\"Waiting for truck\"` |\n");
  ui.Frames([&] { view.Draw(ui.Get(), ImGui::GetContentRegionAvail().x); });
  const ImGuiWindow* box = TableBox();
  ASSERT_NE(box, nullptr);
  EXPECT_GT(box->ScrollMax.x, 0.0F);
  EXPECT_FLOAT_EQ(box->ParentWindow->ScrollMax.x, 0.0F);
}

TEST(MarkdownView, ATableThatFitsDoesNotScroll) {
  UiHarness ui(ChromeTheme::kDark, 900, 300);
  MarkdownView view;
  view.SetSource(
      "| Prop | Type | Default |\n"
      "| --- | --- | --- |\n"
      "| `maxWidth` | `std::string_view` | `\"Waiting for truck\"` |\n");
  ui.Frames([&] { view.Draw(ui.Get(), ImGui::GetContentRegionAvail().x); });
  EXPECT_EQ(TableBox(), nullptr);
}

// Dear ImGui asserts on a table of IMGUI_TABLE_MAX_COLUMNS columns or more. md4c reads no table
// past 128 columns, so none reaches it: the rows stay text.
TEST(MarkdownView, LeavesATableOfMoreColumnsThanDearImGuiHoldsAsText) {
  UiHarness ui(ChromeTheme::kDark, 360, 300);
  std::string row = "|";
  std::string rule = "|";
  for (int column = 0; column <= IMGUI_TABLE_MAX_COLUMNS; ++column) {
    row += " x |";
    rule += " - |";
  }
  MarkdownView view;
  view.SetSource(row + "\n" + rule + "\n" + row + "\n");
  ui.Frames([&] { view.Draw(ui.Get(), ImGui::GetContentRegionAvail().x); });
  EXPECT_EQ(TableBox(), nullptr);
}

// Each cell numbers its links from 0, and a table gives its cells no ID scope of their own: the
// two links would share one ID, and only the first would answer a click.
TEST(MarkdownView, GivesTheLinksOfEveryTableCellAnIdOfTheirOwn) {
  UiHarness ui(ChromeTheme::kDark, 320, 200);
  MarkdownView view;
  view.SetSource(
      "| Link |\n"
      "| --- |\n"
      "| [first](https://example.com/a) |\n"
      "| [second](https://example.com/b) |\n");
  dsb::testing::ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                                      view.Draw(ui.Get(), ImGui::GetContentRegionAvail().x);
                                    }));
  input.Frames(2);
  int links_hovered = 0;
  for (int y = 12; y < 140; y += 4) {  // down the column, over both links
    input.MoveMouse(ImVec2(36.0F, static_cast<float>(y)));
    input.Frames(3);
    links_hovered += ImGui::GetMouseCursor() == ImGuiMouseCursor_Hand ? 1 : 0;
    EXPECT_EQ(ImGui::GetCurrentContext()->DebugDrawIdConflictsId, 0U) << "at y " << y;
  }
  EXPECT_GT(links_hovered, 0);
}

class MarkdownViewGolden : public ::testing::TestWithParam<ChromeTheme> {};

// Tall enough for the whole sample, so that every block is in the picture.
TEST_P(MarkdownViewGolden, DrawsASampleDocument) {
  UiHarness ui(GetParam(), 600, 1140);
  MarkdownView view;
  view.SetSource(SampleDocs());
  ui.Frames([&] { view.Draw(ui.Get(), ImGui::GetContentRegionAvail().x); });
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/markdown_view_" + std::string(ChromeThemeName(GetParam())) + ".png", ui.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, MarkdownViewGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
