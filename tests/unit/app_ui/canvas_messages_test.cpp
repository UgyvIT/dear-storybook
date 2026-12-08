#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "compact_fixture.h"
#include "support/found.h"
#include "support/scripted_input.h"

namespace dsb::app_ui {
namespace {

// The failure card on a phone at twice the size, sized for a finger: narrower than its two
// buttons side by side.
class FailureCardOnAPhone : public CompactShellTest {
 protected:
  // The card, as the last frame drew it.
  static const ImGuiWindow& Card() {
    const ImGuiWindow* card = nullptr;
    for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
      if (window->Active
          && std::string_view(window->Name).find("/failure_") != std::string_view::npos) {
        card = window;
      }
    }
    return dsb::testing::Found(card, "the failure card");
  }

  void Open(const char* story) {
    workbench_.State().ui_scale_percent = 200;
    workbench_.State().touch = true;
    workbench_.State().selected_story_id = story;
    input_.Frames(6);
  }

  // Whether the last frame's items, clipped or not, stayed inside the card.
  static bool Inside() {
    const ImGuiWindow& card = Card();
    return card.DC.CursorMaxPos.x <= card.WorkRect.Max.x;
  }
};

TEST_F(FailureCardOnAPhone, WrapsItsButtonsInsideIt) {
  workbench_.State().mode.scale_percent = 200;  // which the story fails at
  Open("layout-card--default");
  EXPECT_TRUE(Inside());
}

// The error's context, here the story's id, is one word wider than the card.
TEST_F(FailureCardOnAPhone, WrapsTheErrorsContextInsideIt) {
  Open("display-status-badge--missing");
  EXPECT_TRUE(Inside());
}

}  // namespace
}  // namespace dsb::app_ui
