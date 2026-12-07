#include "dsb/harness/default_host_adapter.h"

#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/assets/icons_lucide.h"
#include "dsb/core/mode.h"

#include "support/imgui_fixture.h"

namespace dsb::harness {
namespace {

using testing::ImGuiFixture;

// Applies `mode` with the default adapter in a fresh context and returns the size of an
// auto-resized window holding a few widgets.
ImVec2 MeasureSample(const Mode& mode) {
  ImGuiFixture fixture(800, 600);
  DefaultHostAdapter adapter;
  adapter.LoadFonts(1.0F);
  adapter.ApplyMode(mode);
  ImVec2 size;
  fixture.Frames(
      [&] {
        ImGui::Begin("Sample", nullptr,
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDecoration);
        ImGui::TextUnformatted("Display name");
        ImGui::Button("Save changes");
        bool checked = true;
        ImGui::Checkbox("Notify me", &checked);
        size = ImGui::GetWindowSize();
        ImGui::End();
      },
      3);
  return size;
}

TEST(DefaultHostAdapter, OffersItsThemesAccentsAndDensities) {
  const ModeSpace modes = DefaultHostAdapter().Modes();
  EXPECT_EQ(modes.themes, (std::vector<std::string>{"dark", "light"}));
  EXPECT_EQ(modes.accents.size(), 5U);
  EXPECT_EQ(modes.densities, (std::vector<std::string>{"compact", "normal", "spacious"}));
  EXPECT_EQ(modes.locales, (std::vector<std::string>{"en"}));
  const Mode mode{.theme = "light", .accent = "rose", .density = "compact", .scale_percent = 150};
  EXPECT_TRUE(ValidateMode(mode, modes));
}

TEST(DefaultHostAdapter, DrawsDarkAndLightDifferently) {
  const auto style_of = [](std::string theme) {
    const ImGuiFixture fixture;
    DefaultHostAdapter().ApplyMode(Mode{.theme = std::move(theme)});
    return ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
  };
  const ImVec4 dark = style_of("dark");
  const ImVec4 light = style_of("light");
  EXPECT_LT(dark.x + dark.y + dark.z, 0.5F);
  EXPECT_GT(light.x + light.y + light.z, 2.5F);
}

TEST(DefaultHostAdapter, FallsBackToTheFirstValueOfAnUnknownAxis) {
  const auto colours_of = [](const Mode& mode) {
    const ImGuiFixture fixture;
    DefaultHostAdapter().ApplyMode(mode);
    return std::vector<float>{ImGui::GetStyle().Colors[ImGuiCol_WindowBg].x,
                              ImGui::GetStyle().Colors[ImGuiCol_CheckMark].x,
                              ImGui::GetStyle().FramePadding.x};
  };
  EXPECT_EQ(colours_of(Mode{.theme = "sepia", .accent = "neon", .density = "airy"}),
            colours_of(Mode{}));
}

TEST(DefaultHostAdapter, DoublesEverythingAtScale200) {
  const ImVec2 normal = MeasureSample(Mode{});
  const ImVec2 doubled = MeasureSample(Mode{.scale_percent = 200});
  EXPECT_NEAR(doubled.x, 2.0F * normal.x, 1.0F);
  EXPECT_NEAR(doubled.y, 2.0F * normal.y, 1.0F);
}

TEST(DefaultHostAdapter, OrdersTheDensities) {
  const float compact = MeasureSample(Mode{.density = "compact"}).y;
  const float normal = MeasureSample(Mode{}).y;
  const float spacious = MeasureSample(Mode{.density = "spacious"}).y;
  EXPECT_LT(compact, normal);
  EXPECT_LT(normal, spacious);
}

TEST(DefaultHostAdapter, ClampsTheScale) {
  const ImGuiFixture fixture;
  DefaultHostAdapter().ApplyMode(Mode{.scale_percent = 0});
  EXPECT_FLOAT_EQ(ImGui::GetStyle().FontScaleMain, kMinScalePercent / 100.0F);
}

TEST(DefaultHostAdapter, LoadsItsFontsOnceWithBodyAsTheDefault) {
  const ImGuiFixture fixture;
  EXPECT_EQ(DefaultHostAdapter::Font(DefaultFont::kBody), nullptr);
  DefaultHostAdapter adapter;
  adapter.LoadFonts(1.0F);
  adapter.LoadFonts(1.0F);
  const ImFontAtlas& atlas = *ImGui::GetIO().Fonts;
  ASSERT_EQ(atlas.Fonts.Size, 3);
  EXPECT_EQ(DefaultHostAdapter::Font(DefaultFont::kBody), atlas.Fonts[0]);
}

class EveryDefaultFont : public ::testing::TestWithParam<DefaultFont> {};

TEST_P(EveryDefaultFont, CoversTextAndIcons) {
  const ImGuiFixture fixture;
  DefaultHostAdapter().LoadFonts(1.0F);
  ImFont* const font = DefaultHostAdapter::Font(GetParam());
  ASSERT_NE(font, nullptr);
  EXPECT_TRUE(font->IsGlyphInFont(static_cast<ImWchar>(U'\u0150')));  // Ő
  EXPECT_TRUE(font->IsGlyphInFont(static_cast<ImWchar>(icons::kSearch)));
}

INSTANTIATE_TEST_SUITE_P(Fonts, EveryDefaultFont,
                         ::testing::Values(DefaultFont::kBody, DefaultFont::kStrong,
                                           DefaultFont::kMonospace));

}  // namespace
}  // namespace dsb::harness
