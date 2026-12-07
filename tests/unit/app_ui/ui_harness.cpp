#include "ui_harness.h"

#include <cmath>
#include <cstdint>
#include <functional>
#include <utility>

#include <imgui.h>

#include "theme/apply_theme.h"
#include "theme/fonts.h"

namespace dsb::app_ui::testing {
namespace {

std::uint8_t ToByte(float channel) {
  return static_cast<std::uint8_t>(std::lround(channel * 255.0F));
}

}  // namespace

UiHarness::UiHarness(ChromeTheme theme, int width, int height, float scale)
    : fixture_(width, height),
      tokens_{.theme = theme,
              .colors = &PaletteOf(theme),
              .fonts = LoadFonts(*ImGui::GetIO().Fonts),
              .scale = scale} {
  ApplyTheme(tokens_, ImGui::GetStyle());
}

std::function<void()> UiHarness::InPanel(std::function<void()> body) {
  return [body = std::move(body)] {
    ImGui::SetNextWindowPos(ImVec2(0.0F, 0.0F));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("Panel", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
    body();
    ImGui::End();
  };
}

void UiHarness::Frames(const std::function<void()>& body, int frames) {
  fixture_.Frames(InPanel(body), frames);
}

Image UiHarness::Render(ChromeTheme theme) {
  const ImVec4& app = PaletteOf(theme).bg_app;
  return fixture_.Render(
      Rgba8{.r = ToByte(app.x), .g = ToByte(app.y), .b = ToByte(app.z), .a = 255});
}

}  // namespace dsb::app_ui::testing
