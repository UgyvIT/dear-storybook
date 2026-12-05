// The host adapter of the demo storybook: stories are drawn with demo::ui's theme, built from
// the mode the workbench or the test runner asks for, and with the fonts demo::ui is designed
// with. An application's storybook adapter looks the same, with its own theme and fonts.

#include <imgui.h>

#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"

#include "DemoFonts.h"
#include "DemoModes.h"
#include "demo/ui/Theme.h"

namespace demo::storybook {
namespace {

class DemoAdapter final : public dsb::HostAdapter {
 public:
  void ApplyMode(const dsb::Mode& mode) override {
    ui::Theme theme = ui::MakeTheme(ThemeOptionsFor(mode));
    theme.fonts = FindDemoFonts(*ImGui::GetIO().Fonts);
    ui::SetTheme(theme);
    // A fresh style each time: the mode can change on a context that is already styled.
    ImGuiStyle style;
    ui::ApplyImGuiStyle(theme, style);
    ImGui::GetStyle() = style;
  }

  // Dear ImGui rasterizes glyphs at the size they are drawn at, so the scale needs no handling.
  void LoadFonts(float /*scale*/) override {
    ImFontAtlas& atlas = *ImGui::GetIO().Fonts;
    if (FindDemoFonts(atlas).regular == nullptr) {
      AddDemoFonts(atlas);
    }
  }

  [[nodiscard]] dsb::ModeSpace Modes() const override { return DemoModeSpace(); }
};

}  // namespace
}  // namespace demo::storybook

DSB_REGISTER_HOST_ADAPTER(demo::storybook::DemoAdapter)
