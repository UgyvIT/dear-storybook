#pragma once

#include <imgui.h>
#include <imgui_internal.h>

#include "compact/compact_top_bar.h"
#include "support/found.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {

inline constexpr int kPhoneWidth = 390;  // logical pixels, as a phone's browser reports them
inline constexpr int kPhoneHeight = 844;

// The workbench on a phone-sized window, `scale` device pixels to a logical one: compact.
class CompactShellTest : public WorkbenchUiTest {
 protected:
  explicit CompactShellTest(float scale = 1.0F)
      : WorkbenchUiTest({.deterministic = true}, static_cast<int>(kPhoneWidth * scale),
                        static_cast<int>(kPhoneHeight * scale), scale),
        scale_(scale) {}

  // The centre of the bottom bar's item `index`: Stories, Canvas, Controls, Docs, More.
  [[nodiscard]] ImVec2 BarItem(int index) const {
    constexpr float kBarHeight = 56.0F;
    const float width = static_cast<float>(kPhoneWidth) / 5.0F;
    return {((static_cast<float>(index) + 0.5F) * width) * scale_,
            (static_cast<float>(kPhoneHeight) - (kBarHeight * 0.5F)) * scale_};
  }

  // Where the top bar puts its parts, as it last drew them.
  [[nodiscard]] TopBarLayout TopBar() const {
    const ImGuiWindow& bar =
        dsb::testing::Found(ImGui::FindWindowByName("##toolbar"), "##toolbar window");
    return LayOutTopBar(*workbench_.App().tokens, bar.Pos,
                        ImVec2(bar.Pos.x + bar.Size.x, bar.Pos.y + bar.Size.y));
  }

  // The centre of the top bar's button `index`, left to right: mode, restart, the palette.
  [[nodiscard]] ImVec2 TopBarButton(int index) const {
    const TopBarLayout layout = TopBar();
    const ImVec2 corner = layout.buttons.at(static_cast<std::size_t>(index));
    return {corner.x + (layout.button * 0.5F), corner.y + (layout.button * 0.5F)};
  }

  static bool Shown(const char* window) {
    const ImGuiWindow* found = ImGui::FindWindowByName(window);
    return found != nullptr && found->WasActive;
  }

  float scale_;
};

}  // namespace dsb::app_ui
