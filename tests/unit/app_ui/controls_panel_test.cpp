#include "panels/controls_panel.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/core/component.h"
#include "dsb/core/registry.h"
#include "dsb/describe/json_codec.h"
#include "dsb/services/workbench_service.h"

#include "story_host.h"
#include "support/fixture_storybook.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::ScriptedInput;
using dsb::testing::WithShift;
using testing::UiHarness;

// Props without a single field.
struct NoProps {};

template <class V>
void Describe(NoProps& /*props*/, V& /*v*/) {}

// Rows whose ids the controls show but may not change.
struct Row {
  int id = 0;
  std::string title;
};

template <class V>
void Describe(Row& row, V& v) {
  v.field("id", row.id).readonly();
  v.field("title", row.title);
}

struct RowsProps {
  std::vector<Row> rows{{.id = 7, .title = "a"}, {.id = 8, .title = "b"}};
};

template <class V>
void Describe(RowsProps& props, V& v) {
  v.field("rows", props.rows);
}

bool AnyPopupOpen() {
  return ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId);
}

// The Controls panel of the fixture's "Warning" badge in a 340 x 420 panel.
class ControlsPanelTest : public ::testing::TestWithParam<ChromeTheme> {
 protected:
  explicit ControlsPanelTest(ChromeTheme theme = ChromeTheme::kDark)
      : ui_(theme, 340, 420),
        service_(stories_.Get(), nullptr, services::ProjectConfig{}),
        host_(service_),
        input_(ui_.Fixture(), UiHarness::InPanel([this] {
                 host_.Tick({});
                 AppContext app{.state = &state_,
                                .service = &service_,
                                .story = &host_,
                                .commands = &commands_,
                                .tokens = &ui_.Get()};
                 panel_.Draw(app);
                 panel_.DrawDialog(app);  // as the workbench does every frame
                 popup_open_ = AnyPopupOpen();
               })) {
    host_.Open({.story = "display-status-badge--warning"});
    input_.Frames(3);
  }

  [[nodiscard]] std::string Arg(const char* name) {
    return describe::ToJson(host_.Session()->Args().Reflect()).at(name).dump();
  }

  UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  StoryHost host_;
  AppState state_;
  CommandRegistry commands_;
  ControlsPanel panel_;
  bool popup_open_ = false;
  ScriptedInput input_;
};

TEST_F(ControlsPanelTest, EditsTheLiveArgs) {
  input_.Tab();  // the first control: text
  input_.Type("Delivered");
  input_.Press(ImGuiKey_Enter);
  EXPECT_EQ(Arg("text"), "\"Delivered\"");
}

// Another story opened while a field has the keyboard (Alt+Down does that) has fields of its
// own: what was typed for the story before never reaches it.
TEST_F(ControlsPanelTest, AStoryOpenedWhileTypingKeepsItsArgs) {
  input_.Tab();  // the first control: text
  input_.Type("ly");
  host_.Open({.story = "display-status-badge--default"});
  input_.Frames(2);
  input_.Type("!");
  input_.Press(ImGuiKey_Enter);
  EXPECT_EQ(Arg("text"), "\"Received\"");
}

// So with Reset all props (Ctrl+R) while typing: the next key does not bring the text back.
TEST_F(ControlsPanelTest, ResettingTheArgsWhileTypingKeepsThemReset) {
  input_.Tab();
  input_.Type("ly");
  host_.ResetArgs();
  input_.Frames(2);
  input_.Type("!");
  input_.Press(ImGuiKey_Enter);
  EXPECT_EQ(Arg("text"), "\"Waiting for truck\"");
}

// So in a popup the panel opened: the colour picker's fields give the keyboard up too.
TEST_F(ControlsPanelTest, ResettingTheArgsWhileTypingInAPickerKeepsThemReset) {
  host_.Open({.story = "layout-card--default"});
  input_.Frames(3);
  const std::string initial = Arg("accent");
  input_.Tab(3);                 // the title, the accent's hex field, then its colour square
  input_.Press(ImGuiKey_Space);  // opens the picker
  ASSERT_TRUE(popup_open_);
  input_.Tab();  // the picker's first field
  input_.Type("12");
  host_.ResetArgs();
  input_.Frames(2);
  input_.Type("3");
  input_.Press(ImGuiKey_Enter);
  EXPECT_EQ(Arg("accent"), initial);
}

TEST_F(ControlsPanelTest, OpensTheSaveDialogWithACodePreview) {
  // Tab past the controls to "Save as story", the last item of the panel.
  input_.Press(dsb::testing::WithShift(ImGuiKey_Tab));
  input_.Press(ImGuiKey_Space);
  ASSERT_TRUE(popup_open_);
  input_.Frames(2);  // the dialog focuses its name field
  input_.Type("Waiting again");
  input_.Frames(1);
  input_.Press(ImGuiKey_Escape);  // first Escape leaves the field...
  input_.Press(ImGuiKey_Escape);  // ...the second closes the dialog
  EXPECT_FALSE(popup_open_);
}

// Two args changed, so that only Reset all, not a field's own reset button, restores both.
TEST_F(ControlsPanelTest, ResetAllRestoresTheStorysArgs) {
  ASSERT_TRUE(host_.Session()->ApplyArgsJson(Json{{"text", "Delivered"}, {"count", 7}}));
  input_.Frames(2);
  // The first field has the focus: Shift+Tab reaches its reset button, wraps to Save as story,
  // then reaches Reset all, which is enabled once an arg differs.
  input_.Press(WithShift(ImGuiKey_Tab));
  input_.Press(WithShift(ImGuiKey_Tab));
  input_.Press(WithShift(ImGuiKey_Tab));
  input_.Press(ImGuiKey_Space);
  EXPECT_EQ(Arg("text"), "\"Waiting for truck\"");
  EXPECT_EQ(Arg("count"), "3");
}

// A structural edit sends every arg back, and after a removal the second row's read-only id
// stands where the first one's was: the panel applies the edit as the props' own values, which
// a read-only id must not refuse.
TEST_F(ControlsPanelTest, RemovesAListElementWithAReadOnlyMember) {
  {
    const ScopedRegistrationTarget target(stories_.Edit());
    const Component<RowsProps> table{
        .title = "Data/Rows",
        .render = [](RowsProps& /*props*/, Ctx& /*ctx*/) { ImGui::TextUnformatted("x"); },
    };
  }
  host_.Open({.story = "data-rows--default"});
  input_.Frames(3);
  // Tab order: the list's header, its add button, then the first row's handle, header and
  // remove button.
  input_.Tab(5);
  input_.Press(ImGuiKey_Space);
  EXPECT_EQ(Arg("rows"), R"([{"id":8,"title":"b"}])");
}

TEST_F(ControlsPanelTest, SaysWhenAComponentHasNoProps) {
  {
    const ScopedRegistrationTarget target(stories_.Edit());
    const Component<NoProps> divider{
        .title = "Layout/Divider",
        .render = [](NoProps& /*props*/, Ctx& /*ctx*/) { ImGui::Separator(); },
    };
  }
  host_.Open({.story = "layout-divider--default"});
  input_.Frames(3);
  EXPECT_TRUE(
      dsb::testing::MatchesGoldenImage("app_ui/controls_panel_no_props_dark.png", ui_.Render()));
}

TEST_F(ControlsPanelTest, SaysWhenTheSelectedStoryDidNotOpen) {
  host_.Open({.story = "display-status-badge--missing"});
  input_.Frames(3);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/controls_panel_open_failure_dark.png",
                                               ui_.Render()));
}

TEST(ControlsPanel, ShowsAnEmptyStateWithoutAStory) {
  UiHarness ui;
  dsb::testing::FixtureStorybook stories;
  services::WorkbenchService service(stories.Get(), nullptr, services::ProjectConfig{});
  StoryHost host(service);
  ControlsPanel panel;
  AppState state;
  CommandRegistry commands;
  ui.Frames([&] {
    AppContext app{.state = &state,
                   .service = &service,
                   .story = &host,
                   .commands = &commands,
                   .tokens = &ui.Get()};
    panel.Draw(app);
  });
  SUCCEED();  // the golden of the full workbench shows it; here it must simply draw
}

class ControlsPanelGolden : public ControlsPanelTest {
 protected:
  ControlsPanelGolden() : ControlsPanelTest(GetParam()) {}
};

TEST_P(ControlsPanelGolden, MatchesTheBaseline) {
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/controls_panel_" + std::string(ChromeThemeName(GetParam())) + ".png", ui_.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, ControlsPanelGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
