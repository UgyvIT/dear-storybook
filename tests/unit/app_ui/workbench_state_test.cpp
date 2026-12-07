#include <memory>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"

#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

Json StateOf(const WorkbenchUi& workbench) {
  Expected<Json> state = ParseJson(workbench.StateJson());
  EXPECT_TRUE(state.has_value());
  return state.value_or(Json::object());
}

TEST_F(WorkbenchUiTest, StateNamesTheLayoutStoryAndMode) {
  input_.Frames(3);
  const Json state = StateOf(workbench_);
  EXPECT_EQ(state.value("layout", ""), "desktop");
  EXPECT_EQ(state.value("story", ""), "display-status-badge--default");
  EXPECT_FALSE(state.value("mode", "").empty());
  EXPECT_TRUE(state.value("storyRuns", false));
  EXPECT_EQ(state.value("uiScale", 0), workbench_.State().ui_scale_percent);
}

TEST_F(WorkbenchUiTest, StateSaysWhenATextFieldWaitsForTyping) {
  input_.Frames(3);
  EXPECT_FALSE(StateOf(workbench_).value("keyboard", true));
  input_.Press(ImGuiKey_Slash);  // the story search takes the keyboard
  input_.Frames(2);
  EXPECT_TRUE(StateOf(workbench_).value("keyboard", false));
}

// A host with modes of its own: it offers neither Mode{}'s theme nor the "surface" background.
class DayNightAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {}
  void LoadFonts(float /*scale*/) override {}
  [[nodiscard]] ModeSpace Modes() const override {
    ModeSpace space;
    space.themes = {"day", "night"};
    space.backgrounds = {"page", "card"};
    return space;
  }
};

TEST(WorkbenchUiHost, StartsInTheHostsOwnDefaultModeAndBackground) {
  testing::UiHarness ui(ChromeTheme::kDark, 1280, 800);
  const dsb::testing::FixtureStorybook stories;
  const services::WorkbenchService service(stories.Get(), std::make_unique<DayNightAdapter>(),
                                           services::ProjectConfig{});
  WorkbenchUi workbench(service, {.deterministic = true});
  workbench.Setup(1.0F);
  dsb::testing::ScriptedInput input(ui.Fixture(), [&workbench] { workbench.Frame(); });
  input.Frames(3);
  EXPECT_EQ(workbench.State().mode.theme, "day");
  EXPECT_EQ(workbench.State().canvas.background, "page");
  EXPECT_NE(workbench.Story().Session(), nullptr)
      << workbench.Story().Failure().value_or(Error{}).message;
}

// A host that draws every story on its own ground and offers no backgrounds to pick from.
class NoBackgroundsAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {}
  void LoadFonts(float /*scale*/) override {}
  [[nodiscard]] ModeSpace Modes() const override {
    ModeSpace space;
    space.backgrounds.clear();
    return space;
  }
};

class NoBackgroundsTest : public ::testing::Test {
 protected:
  NoBackgroundsTest() { workbench_.Setup(1.0F); }

  testing::UiHarness ui_{ChromeTheme::kDark, 1280, 800};
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_{stories_.Get(), std::make_unique<NoBackgroundsAdapter>(),
                                      services::ProjectConfig{}};
  WorkbenchUi workbench_{service_, {.deterministic = true}};
  dsb::testing::ScriptedInput input_{ui_.Fixture(), [this] { workbench_.Frame(); }};
};

TEST_F(NoBackgroundsTest, OpensTheStories) {
  input_.Frames(3);
  EXPECT_EQ(workbench_.State().canvas.background, "");
  EXPECT_NE(workbench_.Story().Session(), nullptr)
      << workbench_.Story().Failure().value_or(Error{}).message;
}

// With nothing to pick, the canvas toolbar offers no background: the State pill takes the place
// of the Background pill (see workbench_dark.png), and its popup lists Hover first.
TEST_F(NoBackgroundsTest, TheCanvasToolbarOffersOnlyTheStates) {
  input_.Frames(3);
  input_.Click(ImVec2(600.0F, 80.0F));
  input_.Click(ImVec2(585.0F, 106.0F));
  input_.Frames(2);
  EXPECT_TRUE(workbench_.State().forced.hover);
}

// A window too short for the story list, which scrolls.
class ShortWorkbenchTest : public WorkbenchUiTest {
 protected:
  ShortWorkbenchTest() : WorkbenchUiTest({.deterministic = true}, 1280, 320) {}
};

TEST_F(ShortWorkbenchTest, StateSaysWhatAFingerScrolled) {
  input_.Frames(3);
  EXPECT_FALSE(StateOf(workbench_).contains("scroll"));
  // A swipe up the story list. With a finger the short window is compact: one view at a time.
  workbench_.State().compact_view = "sidebar";
  using Phase = TouchPoint::Phase;
  const ImVec2 from(120.0F, 230.0F);
  workbench_.Touch({.phase = Phase::kDown, .finger = 1, .x = from.x, .y = from.y, .time = 0.0});
  input_.Frames(5);
  for (int step = 1; step <= 10; ++step) {
    const float y = from.y - (10.0F * static_cast<float>(step));
    workbench_.Touch({.phase = Phase::kMove, .finger = 1, .x = from.x, .y = y, .time = step * 0.1});
    input_.Frames(1);
  }
  workbench_.Touch({.phase = Phase::kUp, .finger = 1, .x = from.x, .y = 130.0F, .time = 2.0});
  input_.Frames(5);
  const Json state = StateOf(workbench_);
  ASSERT_TRUE(state.contains("scroll"));
  EXPECT_GT(state.at("scroll").value("y", 0.0), 0.0);
  EXPECT_NE(state.at("scroll").value("window", "").find("tree"), std::string::npos);
  EXPECT_EQ(state.value("layout", ""), "compact");
  EXPECT_EQ(state.value("activeView", ""), "sidebar");
  EXPECT_TRUE(state.at("scroll").at("settled").is_boolean());
}

}  // namespace
}  // namespace dsb::app_ui
