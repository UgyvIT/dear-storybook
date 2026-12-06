#pragma once

#include <functional>
#include <utility>

#include <imgui.h>

#include "demo/ui/Theme.h"
#include "support/imgui_fixture.h"
#include "support/scripted_input.h"

namespace demo::ui::testing {

/// The window the components are drawn in: wide enough for a form row, tall enough for a few.
struct HarnessWindow {
  float width = 400.0F;
  float height = 200.0F;
};

/// Draws components in a window of a private Dear ImGui context, with the theme of the
/// harness's options, and restores the previous theme afterwards.
class ComponentHarness {
 public:
  explicit ComponentHarness(std::function<void()> draw, const ThemeOptions& options = {},
                            HarnessWindow window = {})
      : previous_(CurrentTheme()),
        draw_(std::move(draw)),
        window_(window),
        fixture_(static_cast<int>(window.width), static_cast<int>(window.height)),
        input_(fixture_, [this] { Draw(); }) {
    SetTheme(MakeTheme(options));
  }
  ComponentHarness(const ComponentHarness&) = delete;
  ComponentHarness& operator=(const ComponentHarness&) = delete;
  ComponentHarness(ComponentHarness&&) = delete;
  ComponentHarness& operator=(ComponentHarness&&) = delete;
  ~ComponentHarness() { SetTheme(previous_); }

  [[nodiscard]] dsb::testing::ScriptedInput& Input() { return input_; }

  /// The rectangle of the last item the draw function submitted, as of the last frame.
  [[nodiscard]] const dsb::testing::ItemRect& LastItem() const { return last_item_; }

 private:
  void Draw() {
    ImGui::SetNextWindowPos(ImVec2(0.0F, 0.0F));
    ImGui::SetNextWindowSize(ImVec2(window_.width, window_.height));
    ImGui::Begin("components", nullptr, ImGuiWindowFlags_NoDecoration);
    draw_();
    last_item_ = {.min = ImGui::GetItemRectMin(), .max = ImGui::GetItemRectMax()};
    ImGui::End();
  }

  Theme previous_;
  std::function<void()> draw_;
  HarnessWindow window_;
  dsb::testing::ImGuiFixture fixture_;
  dsb::testing::ScriptedInput input_;
  dsb::testing::ItemRect last_item_{};
};

/// The width of an item rectangle.
[[nodiscard]] inline float Width(const dsb::testing::ItemRect& rect) {
  return rect.max.x - rect.min.x;
}

/// The height of an item rectangle.
[[nodiscard]] inline float Height(const dsb::testing::ItemRect& rect) {
  return rect.max.y - rect.min.y;
}

}  // namespace demo::ui::testing
