// How the workbench theme looks on stock ImGui widgets, in both chrome themes: the picture to
// review when a token changes.

#include <array>
#include <cmath>
#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "support/golden_image.h"
#include "support/imgui_fixture.h"
#include "theme/apply_theme.h"
#include "theme/color.h"
#include "theme/fonts.h"

namespace dsb::app_ui {
namespace {

void Caption(const Tokens& tokens, const char* text) {
  ImGui::PushFont(tokens.fonts.semibold, type_size::kCaption);
  ImGui::PushStyleColor(ImGuiCol_Text, tokens.colors->text_muted);
  ImGui::TextUnformatted(text);
  ImGui::PopStyleColor();
  ImGui::PopFont();
}

void DrawTable() {
  if (ImGui::BeginTable("props", 3, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn("Name");
    ImGui::TableSetupColumn("Type");
    ImGui::TableSetupColumn("Default");
    ImGui::TableHeadersRow();
    for (const auto& row :
         {std::array{"text", "string", "\"Received\""}, std::array{"tone", "Tone", "Info"}}) {
      ImGui::TableNextRow();
      for (const char* cell : row) {
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(cell);
      }
    }
    ImGui::EndTable();
  }
}

void DrawSample(const Tokens& tokens) {
  ImGui::SetNextWindowPos(ImVec2(12.0F, 12.0F));
  ImGui::SetNextWindowSize(ImVec2(396.0F, 336.0F));
  ImGui::Begin("Sample", nullptr, ImGuiWindowFlags_NoDecoration);
  if (ImGui::BeginTabBar("tabs")) {
    for (const char* tab : {"Controls", "Actions", "Logs"}) {
      if (ImGui::BeginTabItem(tab)) {
        ImGui::EndTabItem();
      }
    }
    ImGui::EndTabBar();
  }
  Caption(tokens, "DISPLAY");
  ImGui::Selectable("Status badge", true);
  ImGui::Selectable("Progress bar", false);
  ImGui::PushStyleColor(ImGuiCol_Text, tokens.colors->text_secondary);
  ImGui::TextUnformatted("Secondary text explains a value.");
  ImGui::PopStyleColor();
  static std::array<char, 32> text{"Received"};
  ImGui::InputText("text", text.data(), text.size());
  bool filled = true;
  ImGui::Checkbox("filled", &filled);
  float width = 140.0F;
  ImGui::SliderFloat("maxWidth", &width, 0.0F, 400.0F, "%.0f px");
  ImGui::Button((assets::IconUtf8(icons::kRotateCcw) + " Reset all").c_str());
  ImGui::SameLine();
  ImGui::PushStyleColor(ImGuiCol_Button, tokens.colors->accent);
  ImGui::PushStyleColor(ImGuiCol_Text, tokens.colors->text_on_accent);
  ImGui::Button("Save as story");
  ImGui::PopStyleColor(2);
  ImGui::PushFont(tokens.fonts.mono, type_size::kMono);
  ImGui::TextUnformatted("display-status-badge--default");
  ImGui::PopFont();
  DrawTable();
  ImGui::End();
}

std::uint8_t ToByte(float channel) {
  return static_cast<std::uint8_t>(std::lround(channel * 255.0F));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

class ThemeGolden : public ::testing::TestWithParam<ChromeTheme> {};

TEST_P(ThemeGolden, MatchesTheBaseline) {
  testing::ImGuiFixture fixture(420, 360);
  const Tokens tokens{.theme = GetParam(),
                      .colors = &PaletteOf(GetParam()),
                      .fonts = LoadFonts(*ImGui::GetIO().Fonts)};
  ApplyTheme(tokens, ImGui::GetStyle());
  fixture.Frames([&tokens] { DrawSample(tokens); }, 3);
  const ImVec4& app = tokens.colors->bg_app;
  const Image image =
      fixture.Render(Rgba8{.r = ToByte(app.x), .g = ToByte(app.y), .b = ToByte(app.z), .a = 255});
  EXPECT_TRUE(testing::MatchesGoldenImage(
      "app_ui/theme_" + std::string(ChromeThemeName(GetParam())) + ".png", image));
}

INSTANTIATE_TEST_SUITE_P(Themes, ThemeGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
