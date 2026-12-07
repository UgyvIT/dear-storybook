#include <cstddef>
#include <set>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "compact_fixture.h"
#include "support/found.h"
#include "support/scripted_input.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::ItemRect;

bool Overlap(const ItemRect& a, const ItemRect& b) {
  return a.min.x < b.max.x && b.min.x < a.max.x && a.min.y < b.max.y && b.min.y < a.max.y;
}

// The canvas toolbar on a phone, with the interface at `percent` and sized for a finger.
class CanvasToolbarOnAPhone : public CompactShellTest {
 protected:
  void Open(int percent) {
    workbench_.State().ui_scale_percent = percent;
    workbench_.State().touch = true;
    input_.Frames(3);
  }

  // The toolbar's buttons as Tab reaches them, from the canvas window's first.
  std::vector<ItemRect> Buttons() {
    const ImGuiWindow& canvas =
        dsb::testing::Found(ImGui::FindWindowByName("##compact-canvas"), "##compact-canvas window");
    input_.Click(ImVec2(canvas.Pos.x + 1.0F, canvas.Pos.y + 1.0F));  // the toolbar's inset
    std::vector<ItemRect> buttons;
    std::set<ImGuiID> seen;
    constexpr std::size_t kMost = 20;
    while (buttons.size() < kMost) {
      input_.Tab();
      if (!seen.insert(ImGui::GetCurrentContext()->NavId).second) {
        break;
      }
      buttons.push_back(input_.FocusedRect());
    }
    return buttons;
  }

  // Whether every button lies on the screen, clear of the others.
  ::testing::AssertionResult ApartOnScreen(const std::vector<ItemRect>& buttons) const {
    const float width = static_cast<float>(kPhoneWidth) * scale_;
    for (std::size_t i = 0; i < buttons.size(); ++i) {
      if (buttons[i].min.x < 0.0F || buttons[i].max.x > width) {
        return ::testing::AssertionFailure() << "button " << i << " leaves the screen";
      }
      for (std::size_t j = i + 1; j < buttons.size(); ++j) {
        if (Overlap(buttons[i], buttons[j])) {
          return ::testing::AssertionFailure() << "buttons " << i << " and " << j << " overlap";
        }
      }
    }
    return ::testing::AssertionSuccess();
  }
};

TEST_F(CanvasToolbarOnAPhone, HasRoomForEveryButtonItShows) {
  Open(100);
  const std::vector<ItemRect> buttons = Buttons();
  EXPECT_EQ(buttons.size(),
            6U);  // all but zoom in and out: fit, actual size, three toggles, restart
  EXPECT_TRUE(ApartOnScreen(buttons));
}

// Twice the size: room for fit, restart and a toggle at most, which the toolbar keeps apart.
TEST_F(CanvasToolbarOnAPhone, LeavesOutWhatItHasNoRoomForAtTwiceTheSize) {
  Open(200);
  const std::vector<ItemRect> buttons = Buttons();
  EXPECT_GE(buttons.size(), 2U);
  EXPECT_TRUE(ApartOnScreen(buttons));
}

}  // namespace
}  // namespace dsb::app_ui
