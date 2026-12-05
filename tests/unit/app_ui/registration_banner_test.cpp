#include "registration_banner.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "support/golden_image.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

Error Duplicate() {
  return {.code = ErrorCode::kInvalidArgument,
          .message = "Duplicate story id 'display-status-badge--default'",
          .context = "status_badge.stories.cpp"};
}

Error Nameless() {
  return {.code = ErrorCode::kInvalidArgument,
          .message = "A story of 'Inputs/Slider' has no name",
          .context = "slider.stories.cpp"};
}

TEST(RegistrationSummary, NamesTheOnlyError) {
  EXPECT_EQ(RegistrationSummary(std::vector{Duplicate()}),
            "A story could not be registered: Duplicate story id "
            "'display-status-badge--default'");
}

TEST(RegistrationSummary, CountsTheOthers) {
  EXPECT_EQ(RegistrationSummary(std::vector{Duplicate(), Nameless()}),
            "2 stories could not be registered. Duplicate story id "
            "'display-status-badge--default' (and 1 more)");
  EXPECT_EQ(RegistrationSummary(std::vector<Error>{}), "");
}

TEST(RegistrationDetails, PutsEveryErrorOnItsOwnLine) {
  EXPECT_EQ(RegistrationDetails(std::vector{Duplicate(), Nameless()}),
            Duplicate().ToString() + "\n" + Nameless().ToString() + "\n");
}

class RegistrationBannerTest : public WorkbenchUiTest {
 protected:
  RegistrationBannerTest() {
    stories_.Edit().RecordError(Duplicate());
    stories_.Edit().RecordError(Nameless());
  }
};

// The banner's dismiss button sits at its right end, under the toolbar's 40 pixels.
constexpr ImVec2 kDismiss(1254.0F, 58.0F);

// Where the dock space, and so every panel, starts.
float DockTop() {
  return ImGui::FindWindowByName("##dock-host")->Pos.y;
}

TEST_F(RegistrationBannerTest, ShowsUnderTheToolbar) {
  input_.Frames(3);
  EXPECT_FLOAT_EQ(DockTop(), 40.0F + RegistrationBannerHeight(*workbench_.App().tokens));
  EXPECT_TRUE(
      dsb::testing::MatchesGoldenImage("app_ui/registration_banner_dark.png", ui_.Render()));
}

TEST_F(RegistrationBannerTest, GivesItsPlaceBackWhenDismissed) {
  input_.Frames(3);
  input_.Click(kDismiss);
  input_.Frames(2);
  EXPECT_FLOAT_EQ(DockTop(), 40.0F);
}

TEST_F(WorkbenchUiTest, ShowsNoBannerWithoutErrors) {
  input_.Frames(3);
  EXPECT_FLOAT_EQ(DockTop(), 40.0F);
}

}  // namespace
}  // namespace dsb::app_ui
