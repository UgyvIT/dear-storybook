#include <array>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"
#include "dsb/core/mode.h"
#include "dsb/harness/default_host_adapter.h"
#include "dsb/image/image.h"

#include "support/golden_image.h"
#include "support/imgui_fixture.h"

namespace dsb::harness {
namespace {

using assets::IconUtf8;

void Heading(const char* text) {
  ImGui::PushFont(DefaultHostAdapter::Font(DefaultFont::kStrong), 0.0F);
  ImGui::TextUnformatted(text);
  ImGui::PopFont();
}

void DrawIconRow() {
  constexpr std::array kIcons{icons::kSearch, icons::kSettings,      icons::kUser,
                              icons::kBell,   icons::kMail,          icons::kCalendar,
                              icons::kStar,   icons::kHeart,         icons::kTrash2,
                              icons::kInfo,   icons::kTriangleAlert, icons::kCircleCheck};
  for (const char32_t icon : kIcons) {
    ImGui::TextUnformatted(IconUtf8(icon).c_str());
    ImGui::SameLine();
  }
  ImGui::TextUnformatted("Lucide");
}

// A settings card that touches every colour role of the theme a typical component uses.
void DrawThemeSample() {
  const ImGuiViewport* viewport = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(viewport->Pos);
  ImGui::SetNextWindowSize(viewport->Size);
  ImGui::Begin("Theme sample", nullptr, ImGuiWindowFlags_NoDecoration);
  Heading("Notifications");
  ImGui::TextDisabled("Choose how and when we reach you.");
  ImGui::Separator();
  std::array<char, 32> email{"ada@example.com"};
  ImGui::InputText("Email", email.data(), email.size());
  bool digest = true;
  bool mentions = false;
  ImGui::Checkbox("Weekly digest", &digest);
  ImGui::SameLine();
  ImGui::Checkbox("Mentions", &mentions);
  ImGui::RadioButton("Instant", true);
  ImGui::SameLine();
  ImGui::RadioButton("Hourly", false);
  float volume = 0.65F;
  ImGui::SliderFloat("Volume", &volume, 0.0F, 1.0F, "%.2f");
  ImGui::ProgressBar(0.42F, ImVec2(-FLT_MIN, 0.0F));
  ImGui::Selectable("Selected row", true);
  ImGui::Selectable("Another row", false);
  ImGui::Button((IconUtf8(icons::kCheck) + " Save").c_str());
  ImGui::SameLine();
  ImGui::Button("Cancel");
  ImGui::SameLine();
  ImGui::TextLink("Learn more");
  ImGui::PushFont(DefaultHostAdapter::Font(DefaultFont::kMonospace), 0.0F);
  ImGui::TextUnformatted("id 0x3F2A  16.7 ms  {\"ok\": true}");
  ImGui::PopFont();
  DrawIconRow();
  ImGui::End();
}

std::uint8_t ToByte(float channel) {
  return static_cast<std::uint8_t>(std::lround(channel * 255.0F));
}

class DefaultThemeGolden : public ::testing::TestWithParam<std::string_view> {};

TEST_P(DefaultThemeGolden, MatchesTheBaseline) {
  testing::ImGuiFixture fixture(380, 360);
  DefaultHostAdapter adapter;
  adapter.LoadFonts(1.0F);
  adapter.ApplyMode(Mode{.theme = std::string(GetParam())});
  fixture.Frames(DrawThemeSample, 3);
  // The window's own colour behind it, so its rounded corners blend into the surface.
  const ImVec4 surface = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
  const Image image = fixture.Render(
      Rgba8{.r = ToByte(surface.x), .g = ToByte(surface.y), .b = ToByte(surface.z), .a = 255});
  EXPECT_TRUE(testing::MatchesGoldenImage(
      "harness/default_theme_" + std::string(GetParam()) + ".png", image));
}

INSTANTIATE_TEST_SUITE_P(Themes, DefaultThemeGolden, ::testing::Values("dark", "light"));

}  // namespace
}  // namespace dsb::harness
