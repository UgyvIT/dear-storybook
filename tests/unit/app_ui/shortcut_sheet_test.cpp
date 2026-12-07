#include "shortcut_sheet.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "shortcuts.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

class ShortcutSheetTest : public ::testing::Test {
 protected:
  ShortcutSheetTest() {
    commands_.Add({.id = "sidebar.search",
                   .title = "Search stories",
                   .shortcut = shortcut::kFocusSearch,
                   .alternate_shortcut = shortcut::kFocusSearchAlternate,
                   .run = [] {}});
    commands_.Add({.id = "canvas.toggle-grid",
                   .title = "Toggle grid",
                   .shortcut = shortcut::kToggleGrid,
                   .run = [] {}});
    commands_.Add({.id = "canvas.copy-image", .title = "Copy image", .run = [] {}});
    commands_.Add({.id = "help.about", .title = "About", .shortcut = ImGuiKey_F12, .run = [] {}});
  }

  [[nodiscard]] std::vector<std::string> Titles() const {
    std::vector<std::string> titles;
    for (const ShortcutGroup& group : BuildShortcutSheet(commands_.All())) {
      titles.push_back(group.title);
    }
    return titles;
  }

  [[nodiscard]] ShortcutGroup Group(std::string_view title) const {
    for (const ShortcutGroup& group : BuildShortcutSheet(commands_.All())) {
      if (group.title == title) {
        return group;
      }
    }
    return {};
  }

  CommandRegistry commands_;
};

TEST_F(ShortcutSheetTest, GroupsCommandsByTheirIdInRegistrationOrder) {
  EXPECT_EQ(Titles(), (std::vector<std::string>{"Stories", "Canvas", "Help", "Story tree"}));
}

TEST_F(ShortcutSheetTest, ListsBothChordsOfACommand) {
  const ShortcutGroup stories = Group("Stories");
  ASSERT_EQ(stories.lines.size(), 1U);
  EXPECT_EQ(stories.lines[0],
            (ShortcutLine{.action = "Search stories",
                          .keys = {FormatChord(shortcut::kFocusSearch),
                                   FormatChord(shortcut::kFocusSearchAlternate)}}));
}

TEST_F(ShortcutSheetTest, LeavesOutCommandsWithoutAShortcut) {
  const ShortcutGroup canvas = Group("Canvas");
  EXPECT_TRUE(std::ranges::none_of(
      canvas.lines, [](const ShortcutLine& line) { return line.action == "Copy image"; }));
}

TEST_F(ShortcutSheetTest, AddsTheKeysPanelsHandleThemselves) {
  const ShortcutGroup canvas = Group("Canvas");
  EXPECT_EQ(canvas.lines.front().action, "Toggle grid");  // commands first
  EXPECT_EQ(canvas.lines.back(),
            (ShortcutLine{.action = "Take the keyboard back", .keys = {"Esc"}}));
  EXPECT_EQ(Group("Story tree").lines.size(), 3U);
}

TEST_F(ShortcutSheetTest, NamesTheWheelsModifierAMacPresses) {
  testing::UiHarness ui;
  ImGui::GetIO().ConfigMacOSXBehaviors = true;
  const ShortcutGroup canvas = Group("Canvas");
  ImGui::GetIO().ConfigMacOSXBehaviors = false;
  EXPECT_TRUE(std::ranges::any_of(canvas.lines, [](const ShortcutLine& line) {
    return line.keys == std::vector<std::string>{"Cmd+Wheel"};
  }));
}

TEST(SplitColumns, BalancesTheColumnsByLines) {
  const auto group = [](std::size_t lines) {
    return ShortcutGroup{.title = "", .lines = std::vector<ShortcutLine>(lines)};
  };
  // Heights 4, 3, 2, 5 (titles count): 7 on the left, 7 on the right.
  EXPECT_EQ(SplitColumns(std::vector{group(3), group(2), group(1), group(4)}), 2U);
  // One tall group still goes left, alone.
  EXPECT_EQ(SplitColumns(std::vector{group(9), group(1)}), 1U);
  EXPECT_EQ(SplitColumns(std::vector<ShortcutGroup>{}), 0U);
}

}  // namespace
}  // namespace dsb::app_ui
