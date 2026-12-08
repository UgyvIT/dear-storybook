#include "registration_banner.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "support/found.h"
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
  explicit RegistrationBannerTest(int width = 1280, int height = 800)
      : WorkbenchUiTest({.deterministic = true}, width, height) {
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
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/registration_banner_dark.png", Rendered()));
}

TEST_F(RegistrationBannerTest, GivesItsPlaceBackWhenDismissed) {
  input_.Frames(3);
  input_.Click(kDismiss);
  input_.Frames(2);
  EXPECT_FLOAT_EQ(DockTop(), 40.0F);
}

// A phone at twice the size, sized for a finger.
class RegistrationBannerOnAPhone : public RegistrationBannerTest {
 protected:
  RegistrationBannerOnAPhone() : RegistrationBannerTest(390, 844) {
    workbench_.State().ui_scale_percent = 200;
    workbench_.State().touch = true;
  }

  static const ImGuiWindow& Banner() {
    return dsb::testing::Found(ImGui::FindWindowByName("##registration-banner"),
                               "the registration banner");
  }

  // Focuses the banner's first button, copy, and returns where it is.
  dsb::testing::ItemRect FocusCopyButton() {
    input_.Frames(3);
    const ImGuiWindow& banner = Banner();
    input_.Click(ImVec2(banner.Pos.x + 2.0F, banner.Pos.y + (banner.Size.y * 0.5F)));
    input_.Tab();
    return input_.FocusedRect();
  }
};

// The labelled copy button took all the room the summary had: the banner said nothing but its
// icon. There the button keeps only its icon, and the summary two fifths of the banner.
TEST_F(RegistrationBannerOnAPhone, KeepsRoomForItsSummary) {
  const dsb::testing::ItemRect copy = FocusCopyButton();
  EXPECT_FLOAT_EQ(copy.max.x - copy.min.x, copy.max.y - copy.min.y);
  EXPECT_GE(copy.min.x, Banner().Pos.x + (Banner().Size.x * 0.4F));
}

// Sized for a finger, the buttons were taller than the banner and reached past both its edges.
TEST_F(RegistrationBannerOnAPhone, HoldsItsButtonsInsideIt) {
  const dsb::testing::ItemRect copy = FocusCopyButton();
  const ImGuiWindow& banner = Banner();
  EXPECT_GE(copy.min.y, banner.Pos.y);
  EXPECT_LE(copy.max.y, banner.Pos.y + banner.Size.y);
}

// The summary was cut where the copy button begins, mid-letter and against its icon. It ends in
// an ellipsis a gap before the button: just left of the button only the banner's tint shows.
TEST_F(RegistrationBannerOnAPhone, EndsItsSummaryAGapBeforeTheCopyButton) {
  const dsb::testing::ItemRect copy = FocusCopyButton();
  const ImGuiWindow& banner = Banner();
  // The focus goes to the canvas: a focused button's outline would cover the strip.
  input_.Click(
      ImVec2(banner.Pos.x + (banner.Size.x * 0.5F), banner.Pos.y + (banner.Size.y * 4.0F)));
  const Image image = Rendered();
  const int middle = static_cast<int>(banner.Pos.y + (banner.Size.y * 0.5F));
  const Rgba8 tint = image.At(static_cast<int>(banner.Pos.x) + 1, middle);
  constexpr int kStrip = 12;  // within the gap
  const int button = static_cast<int>(copy.min.x);
  for (int y = middle - kStrip; y <= middle + kStrip; ++y) {
    for (int x = button - kStrip; x < button; ++x) {
      ASSERT_EQ(image.At(x, y), tint) << "at " << x << ", " << y;
    }
  }
}

TEST_F(WorkbenchUiTest, ShowsNoBannerWithoutErrors) {
  input_.Frames(3);
  EXPECT_FLOAT_EQ(DockTop(), 40.0F);
}

}  // namespace
}  // namespace dsb::app_ui
