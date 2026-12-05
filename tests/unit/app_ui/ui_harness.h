#pragma once

#include <functional>

#include "dsb/image/image.h"

#include "support/imgui_fixture.h"
#include "theme/tokens.h"

namespace dsb::app_ui::testing {

/// An ImGuiFixture set up as the workbench sets up its context: the chrome theme applied, the
/// workbench fonts loaded. Bodies run inside one panel window that fills the display, the way
/// widgets run inside a docked panel.
class UiHarness {
 public:
  explicit UiHarness(ChromeTheme theme = ChromeTheme::kDark, int width = 320, int height = 200,
                     float scale = 1.0F);

  [[nodiscard]] const Tokens& Get() const noexcept { return tokens_; }
  [[nodiscard]] dsb::testing::ImGuiFixture& Fixture() noexcept { return fixture_; }

  /// `body` wrapped in the panel window, for ScriptedInput.
  [[nodiscard]] static std::function<void()> InPanel(std::function<void()> body);

  /// Runs `frames` frames of `body` in the panel.
  void Frames(const std::function<void()>& body, int frames = 3);

  /// The last frame over the app background.
  [[nodiscard]] Image Render();

 private:
  dsb::testing::ImGuiFixture fixture_;
  Tokens tokens_;
};

}  // namespace dsb::app_ui::testing
