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
};

TEST_F(FailureCardOnAPhone, WrapsItsButtonsInsideIt) {
  workbench_.State().ui_scale_percent = 200;
  workbench_.State().touch = true;
  workbench_.State().selected_story_id = "layout-card--default";
  workbench_.State().mode.scale_percent = 200;  // which the story fails at
  input_.Frames(6);
  const ImGuiWindow& card = Card();
  // Where the last frame's items reached, clipped or not.
  EXPECT_LE(card.DC.CursorMaxPos.x, card.WorkRect.Max.x);
}

}  // namespace
}  // namespace dsb::app_ui
