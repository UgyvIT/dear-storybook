#include "shortcuts.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/scripted_input.h"
#include "ui_harness.h"
#include "widgets/search_box.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::ScriptedInput;
using dsb::testing::WithCtrl;
using testing::UiHarness;
using Ids = std::vector<std::string>;

// Chords no command of the workbench takes, for tests of formatting and dispatch alone.
constexpr ImGuiKeyChord kCtrlShiftC = shortcut::CtrlShift(ImGuiKey_C);
constexpr ImGuiKeyChord kCtrlL = shortcut::Ctrl(ImGuiKey_L);

TEST(FormatChord, SpellsChordsTheWayTheWorkbenchShowsThem) {
  EXPECT_EQ(FormatChord(kCtrlShiftC), "Ctrl+Shift+C");
  EXPECT_EQ(FormatChord(shortcut::kShortcutOverlay), "F1");
  EXPECT_EQ(FormatChord(shortcut::kFocusSearch), "/");
  EXPECT_EQ(FormatChord(shortcut::kNextStory), "Alt+Down");
  EXPECT_EQ(FormatChord(shortcut::kZoomIn), "Ctrl+=");
  EXPECT_EQ(FormatChord(shortcut::kZoomOut), "Ctrl+-");
  EXPECT_EQ(FormatChord(shortcut::kZoomActualSize), "Ctrl+0");
  EXPECT_EQ(FormatChord(shortcut::kReleaseInput), "Esc");
  EXPECT_EQ(FormatChord(shortcut::kRightTabs[2]), "Alt+3");
}

// ImGui's Mac behaviour swaps the keys (io.ConfigMacOSXBehaviors): a Ctrl chord is pressed with
// Cmd there, and a Super chord with Ctrl.
TEST(FormatChord, NamesTheKeysAMacPresses) {
  UiHarness ui;
  ImGui::GetIO().ConfigMacOSXBehaviors = true;
  EXPECT_EQ(FormatChord(kCtrlShiftC), "Cmd+Shift+C");
  const auto super_k = static_cast<ImGuiKeyChord>(static_cast<unsigned>(ImGuiMod_Super)
                                                  | static_cast<unsigned>(ImGuiKey_K));
  EXPECT_EQ(FormatChord(super_k), "Ctrl+K");
  EXPECT_EQ(FormatChord(shortcut::kNextStory), "Alt+Down");
  ImGui::GetIO().ConfigMacOSXBehaviors = false;
  EXPECT_EQ(FormatChord(kCtrlShiftC), "Ctrl+Shift+C");
}

TEST(FormatChord, CoversTheOtherKeys) {
  EXPECT_EQ(FormatChord(ImGuiKey_None), "");
  EXPECT_EQ(FormatChord(ImGuiKey_F12), "F12");
  EXPECT_EQ(FormatChord(ImGuiKey_KeypadAdd), "Num+");
  EXPECT_EQ(FormatChord(ImGuiKey_Keypad7), "Num7");
  EXPECT_EQ(FormatChord(ImGuiKey_CapsLock), "CapsLock");
  EXPECT_EQ(FormatChord(ImGuiMod_Ctrl), "Ctrl");
}

TEST(ConflictsWithTyping, HoldsForUnmodifiedCharacterAndEditingKeys) {
  EXPECT_TRUE(ConflictsWithTyping(shortcut::kToggleGrid));
  EXPECT_TRUE(ConflictsWithTyping(shortcut::kFocusSearch));
  EXPECT_TRUE(ConflictsWithTyping(shortcut::kCentreTabs[0]));
  EXPECT_TRUE(ConflictsWithTyping(dsb::testing::WithShift(ImGuiKey_G)));
  EXPECT_TRUE(ConflictsWithTyping(shortcut::kReleaseInput));
  EXPECT_TRUE(ConflictsWithTyping(ImGuiKey_LeftArrow));
}

TEST(ConflictsWithTyping, DoesNotHoldForCommandChordsAndFunctionKeys) {
  EXPECT_FALSE(ConflictsWithTyping(shortcut::kCommandPalette));
  EXPECT_FALSE(ConflictsWithTyping(shortcut::kRightTabs[0]));
  EXPECT_FALSE(ConflictsWithTyping(shortcut::kRestartStory));
  EXPECT_FALSE(ConflictsWithTyping(shortcut::kShortcutOverlay));
  EXPECT_FALSE(ConflictsWithTyping(ImGuiKey_None));
}

// A panel with a search box, and the dispatch after it as the workbench runs it every frame.
class DispatchTest : public ::testing::Test {
 protected:
  DispatchTest() {
    Register({.id = "search.focus",
              .shortcut = shortcut::kFocusSearch,
              .alternate_shortcut = shortcut::kFocusSearchAlternate});
    Register({.id = "app.palette", .shortcut = shortcut::kCommandPalette});
    Register({.id = "canvas.grid", .shortcut = shortcut::kToggleGrid});
    Register({.id = "story.restart", .shortcut = shortcut::kRestartStory, .enabled = [this] {
                return restart_enabled_;
              }});
    Register({.id = "canvas.zoom-in", .shortcut = shortcut::kZoomIn, .repeat = true});
    Register({.id = "canvas.zoom-out", .shortcut = shortcut::kZoomOut});
    input_.Frames(2);
  }

  void Register(Command command) {
    command.title = command.id;
    command.run = [this, id = command.id] { executed_.push_back(id); };
    commands_.Add(std::move(command));
  }

  void Frame() {
    panel_();
    std::string id = DispatchShortcuts(commands_);
    if (!id.empty()) {
      dispatched_.push_back(std::move(id));
    }
  }

  // The request activates the field a frame later, and ImGui reports text input the frame
  // after that.
  void FocusSearch() {
    focus_ = true;
    input_.Frames(3);
  }

  // Holds Ctrl and `key` down for `frames` frames, then lets go.
  void HoldWithCtrl(ImGuiKey key, int frames) {
    ImGuiIO& io = ui_.Fixture().IO();
    io.AddKeyEvent(ImGuiMod_Ctrl, true);
    io.AddKeyEvent(key, true);
    input_.Frames(frames);
    io.AddKeyEvent(key, false);
    io.AddKeyEvent(ImGuiMod_Ctrl, false);
    input_.Frames(1);
  }

  UiHarness ui_;
  CommandRegistry commands_;
  std::string text_;
  bool focus_ = false;
  bool restart_enabled_ = true;
  Ids dispatched_;
  Ids executed_;
  std::function<void()> panel_ = UiHarness::InPanel([this] {
    static_cast<void>(SearchBox(ui_.Get(), "search", text_, {.focus = focus_}));
    focus_ = false;
  });
  ScriptedInput input_{ui_.Fixture(), [this] { Frame(); }};
};

TEST_F(DispatchTest, RunsTheCommandOfAPressedChord) {
  input_.Press(shortcut::kCommandPalette);
  EXPECT_EQ(dispatched_, (Ids{"app.palette"}));
  EXPECT_EQ(executed_, dispatched_);
}

TEST_F(DispatchTest, RunsSingleKeyShortcutsWhenNotTyping) {
  input_.Press(shortcut::kToggleGrid);
  input_.Press(shortcut::kFocusSearch);
  EXPECT_EQ(dispatched_, (Ids{"canvas.grid", "search.focus"}));
}

TEST_F(DispatchTest, IgnoresSingleKeyShortcutsWhileTyping) {
  FocusSearch();
  ASSERT_TRUE(input_.IsEditingText());
  input_.Press(shortcut::kToggleGrid);
  input_.Press(shortcut::kFocusSearch);
  EXPECT_TRUE(input_.IsEditingText());
  EXPECT_EQ(dispatched_, Ids{});
}

TEST_F(DispatchTest, RunsModifiedAndFunctionKeyShortcutsWhileTyping) {
  FocusSearch();
  ASSERT_TRUE(input_.IsEditingText());
  input_.Press(shortcut::kCommandPalette);
  input_.Press(shortcut::kRestartStory);
  EXPECT_EQ(dispatched_, (Ids{"app.palette", "story.restart"}));
}

TEST_F(DispatchTest, SkipsADisabledCommandUntilItIsEnabled) {
  restart_enabled_ = false;
  input_.Press(shortcut::kRestartStory);
  EXPECT_EQ(dispatched_, Ids{});
  restart_enabled_ = true;
  input_.Press(shortcut::kRestartStory);
  EXPECT_EQ(dispatched_, (Ids{"story.restart"}));
}

TEST_F(DispatchTest, RunsTheAlternateShortcut) {
  input_.Press(shortcut::kFocusSearchAlternate);
  EXPECT_EQ(dispatched_, (Ids{"search.focus"}));
}

TEST_F(DispatchTest, RunsTheFirstEnabledCommandOfASharedChordOnly) {
  Register({.id = "link.disabled", .shortcut = kCtrlL, .enabled = [] { return false; }});
  Register({.id = "link.first", .shortcut = kCtrlL});
  Register({.id = "link.second", .shortcut = kCtrlL});
  input_.Frames(2);
  input_.Press(kCtrlL);
  EXPECT_EQ(dispatched_, (Ids{"link.first"}));
}

TEST_F(DispatchTest, RepeatsOnlyRepeatingCommandsWhileTheChordIsHeld) {
  constexpr int kFrames = 60;  // one second: past the repeat delay, many repeat periods
  HoldWithCtrl(ImGuiKey_Equal, kFrames);
  const auto zoom_ins = std::ranges::count(dispatched_, std::string("canvas.zoom-in"));
  HoldWithCtrl(ImGuiKey_Minus, kFrames);
  const auto zoom_outs = std::ranges::count(dispatched_, std::string("canvas.zoom-out"));
  EXPECT_GT(zoom_ins, 1);
  EXPECT_EQ(zoom_outs, 1);
}

TEST_F(DispatchTest, IgnoresChordsWithoutACommand) {
  input_.Press(WithCtrl(ImGuiKey_J));
  input_.Press(ImGuiKey_X);
  EXPECT_EQ(dispatched_, Ids{});
}

}  // namespace
}  // namespace dsb::app_ui
