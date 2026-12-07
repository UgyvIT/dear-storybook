#include "panels/code_panel.h"

#include <memory>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/services/workbench_service.h"

#include "panel_scene.h"
#include "support/fixture_storybook.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"

namespace dsb::app_ui {
namespace {

using testing::PanelScene;

constexpr const char* kWarning = "display-status-badge--warning";
constexpr const char* kProgram = "demo_storybook";

using CodeScene = PanelScene<CodePanel>;

// Props that give the snippet several lines, with strings, numbers and a keyword.
Json EditedArgs() {
  return Json{
      {"text", "Delivered to the north dock"}, {"filled", false}, {"maxWidth", 120}, {"count", 7}};
}

TEST(BuildStoryCode, WritesTheSnippetTheArgsAndTheLinkOfTheLiveArgs) {
  const dsb::testing::FixtureStorybook stories;
  const services::WorkbenchService service(stories.Get(), nullptr, services::ProjectConfig{});
  Expected<std::unique_ptr<harness::StorySession>> session =
      service.OpenSession({.story = kWarning});
  ASSERT_TRUE(session);
  harness::StorySession& live = **session;

  const StoryCode code = BuildStoryCode(service, kWarning, live, {.program = kProgram});
  EXPECT_EQ(code.snippet,
            "StatusBadge(\"##id\", {.text = \"Waiting for truck\", .tone = Tone::Warning});\n");
  EXPECT_EQ(ParseJson(code.args)->at("text"), "Waiting for truck");
  EXPECT_TRUE(code.args.find("\n  \"tone\": ") != std::string::npos) << "pretty JSON";
  EXPECT_EQ(code.link,
            "demo_storybook gui --story display-status-badge--warning --mode 'dark,normal,100'");

  ASSERT_TRUE(live.ApplyArgsJson(Json{{"text", "Delivered"}}));
  const StoryCode edited = BuildStoryCode(service, kWarning, live, {.program = kProgram});
  EXPECT_TRUE(edited.snippet.find(R"(.text = "Delivered")") != std::string::npos);
  EXPECT_EQ(ParseJson(edited.args)->at("text"), "Delivered");
  // The link carries what differs from the story's own args, not every arg.
  EXPECT_TRUE(edited.link.ends_with(R"( --args '{"text":"Delivered"}')"));
}

TEST(BuildStoryCode, WritesAUrlInAWebPage) {
  const dsb::testing::FixtureStorybook stories;
  const services::WorkbenchService service(stories.Get(), nullptr, services::ProjectConfig{});
  Expected<std::unique_ptr<harness::StorySession>> session =
      service.OpenSession({.story = kWarning});
  ASSERT_TRUE(session);
  ASSERT_TRUE((*session)->ApplyArgsJson(Json{{"text", "Hi"}}));

  const StoryCode code =
      BuildStoryCode(service, kWarning, **session,
                     {.program = kProgram, .page_address = "http://localhost:8080/demo.html"});
  EXPECT_EQ(code.link,
            "http://localhost:8080/demo.html?story=display-status-badge--warning"
            "&mode=dark,normal,100&args=%7B%22text%22:%22Hi%22%7D");
}

TEST(CodePanel, CopiesTheSnippetTheArgsAndTheLink) {
  CodeScene scene(ChromeTheme::kDark, 560, 600, std::string(kProgram));
  scene.Open({.story = kWarning});
  const StoryCode code =
      BuildStoryCode(scene.service, kWarning, *scene.host.Session(), {.program = kProgram});
  scene.input.Tab();  // the snippet's copy button
  scene.input.Press(ImGuiKey_Space);
  EXPECT_EQ(ImGui::GetClipboardText(), code.snippet);
  scene.input.Tab();  // the args'
  scene.input.Press(ImGuiKey_Space);
  EXPECT_EQ(ImGui::GetClipboardText(), code.args);
  scene.input.Tab();  // the link's
  scene.input.Press(ImGuiKey_Space);
  EXPECT_EQ(ImGui::GetClipboardText(), code.link);
}

TEST(CodePanel, SaysCopiedForAMoment) {
  CodeScene scene(ChromeTheme::kDark, 560, 600, std::string(kProgram));
  scene.Open({.story = kWarning});
  scene.input.Tab();
  const float copy = scene.input.FocusedRect().max.x - scene.input.FocusedRect().min.x;
  scene.input.Press(ImGuiKey_Space);
  const float copied = scene.input.FocusedRect().max.x - scene.input.FocusedRect().min.x;
  EXPECT_GT(copied, copy);  // "Copied" is the longer word
  scene.input.Frames(100);  // 1.7 s at the fixture's 60 frames a second
  EXPECT_FLOAT_EQ(scene.input.FocusedRect().max.x - scene.input.FocusedRect().min.x, copy);
}

TEST(CodePanel, FollowsTheControls) {
  CodeScene scene(ChromeTheme::kDark, 560, 600, std::string(kProgram));
  scene.Open({.story = kWarning});
  ASSERT_TRUE(scene.host.Session()->ApplyArgsJson(Json{{"count", 42}}));
  scene.input.Frames(1);
  scene.input.Tab();
  scene.input.Press(ImGuiKey_Space);
  EXPECT_TRUE(std::string(ImGui::GetClipboardText()).find(".count = 42") != std::string::npos);
}

class CodePanelGolden : public ::testing::TestWithParam<ChromeTheme> {};

TEST_P(CodePanelGolden, HighlightsTheCodeInShadesOfTheText) {
  CodeScene scene(GetParam(), 560, 600, std::string(kProgram));
  scene.Open({.story = kWarning});
  ASSERT_TRUE(scene.host.Session()->ApplyArgsJson(EditedArgs()));
  scene.input.Frames(2);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/code_panel_" + std::string(ChromeThemeName(GetParam())) + ".png", scene.ui.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, CodePanelGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

TEST(CodePanel, ShowsAnEmptyStateWithoutAStory) {
  CodeScene scene(ChromeTheme::kDark, 560, 300, std::string(kProgram));
  scene.input.Frames(3);
  EXPECT_TRUE(
      dsb::testing::MatchesGoldenImage("app_ui/code_panel_empty_dark.png", scene.ui.Render()));
}

}  // namespace
}  // namespace dsb::app_ui
