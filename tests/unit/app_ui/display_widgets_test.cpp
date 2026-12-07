#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/scripted_input.h"
#include "support/wcag.h"
#include "theme/color.h"
#include "ui_harness.h"
#include "widgets/badge.h"
#include "widgets/key_hint.h"
#include "widgets/scopes.h"
#include "widgets/text.h"
#include "widgets/tooltip.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

TEST(Badge, KeepsItsTextReadableInEveryToneAndTheme) {
  for (const ChromeTheme theme : {ChromeTheme::kDark, ChromeTheme::kLight}) {
    for (const BadgeTone tone : {BadgeTone::kNeutral, BadgeTone::kAccent, BadgeTone::kDanger}) {
      const BadgeColors colors = BadgeColorsOf(PaletteOf(theme), tone);
      EXPECT_GE(dsb::testing::Contrast(ToU32(colors.text), ToU32(colors.fill)),
                dsb::testing::kTextContrast)
          << ChromeThemeName(theme) << " tone " << static_cast<int>(tone);
    }
  }
}

TEST(Badge, GrowsWithItsText) {
  const UiHarness ui;
  EXPECT_GT(BadgeSize(ui.Get(), "128").x, BadgeSize(ui.Get(), "8").x);
  EXPECT_EQ(BadgeSize(ui.Get(), "128").y, BadgeSize(ui.Get(), "8").y);
}

TEST(KeyHint, ScalesWithTheDisplay) {
  ImVec2 normal;
  {
    const UiHarness ui(ChromeTheme::kDark, 320, 200, 1.0F);
    normal = KeyHintSize(ui.Get(), "Ctrl+K");
  }
  const UiHarness ui(ChromeTheme::kDark, 320, 200, 2.0F);
  const ImVec2 dense = KeyHintSize(ui.Get(), "Ctrl+K");
  // Glyph advances round to whole pixels at each size, so allow a pixel either way.
  EXPECT_NEAR(dense.x, 2.0F * normal.x, 1.5F);
  EXPECT_NEAR(dense.y, 2.0F * normal.y, 1.5F);
}

TEST(TextTone, MapsEachToneToItsToken) {
  const Palette& p = PaletteOf(ChromeTheme::kDark);
  EXPECT_EQ(&ToneColor(p, TextTone::kPrimary), &p.text_primary);
  EXPECT_EQ(&ToneColor(p, TextTone::kMuted), &p.text_muted);
  EXPECT_EQ(&ToneColor(p, TextTone::kDanger), &p.danger);
}

// What the scopes change, read from the current context.
struct StyleState {
  const ImFont* font = nullptr;
  float font_size = 0.0F;
  float text_red = 0.0F;
  float padding_x = 0.0F;
  ImGuiID row_id = 0;

  bool operator==(const StyleState&) const = default;
};

StyleState Capture() {
  return {.font = ImGui::GetFont(),
          .font_size = ImGui::GetFontSize(),
          .text_red = ImGui::GetStyle().Colors[ImGuiCol_Text].x,
          .padding_x = ImGui::GetStyle().FramePadding.x,
          .row_id = ImGui::GetID("row")};
}

TEST(Scopes, RestoreTheStyleStacks) {
  UiHarness ui;
  const Tokens& t = ui.Get();
  StyleState before;
  StyleState inside;
  StyleState after;
  ui.Frames(
      [&] {
        before = Capture();
        {
          const FontScope mono(t.fonts.mono, type_size::kHeading1);
          const ColorScope colors{{ImGuiCol_Text, t.colors->danger},
                                  {ImGuiCol_Button, t.colors->accent}};
          const StyleScope padding(ImGuiStyleVar_FramePadding, ImVec2(1.0F, 1.0F));
          const IdScope id("controls");
          inside = Capture();
        }
        after = Capture();
      },
      1);
  EXPECT_EQ(inside.font, t.fonts.mono);
  EXPECT_EQ(inside.text_red, t.colors->danger.x);
  EXPECT_EQ(inside.padding_x, 1.0F);
  EXPECT_NE(inside.row_id, before.row_id);
  EXPECT_EQ(after, before);
}

TEST(ItemTooltip, AppearsAfterTheHoverDelayAndLeavesWithTheMouse) {
  UiHarness ui;
  ImVec2 centre;
  bool shown = false;
  dsb::testing::ScriptedInput input(
      ui.Fixture(), UiHarness::InPanel([&] {
        ImGui::Button("Reset");
        centre = ImVec2((ImGui::GetItemRectMin().x + ImGui::GetItemRectMax().x) / 2.0F,
                        (ImGui::GetItemRectMin().y + ImGui::GetItemRectMax().y) / 2.0F);
        shown = ItemTooltip(ui.Get(), "Reset all args", "Ctrl+R");
      }));
  input.Frames(2);
  input.MoveMouse(centre);
  EXPECT_FALSE(shown) << "a tooltip must not flash up while the mouse passes over";
  input.Frames(30);
  EXPECT_TRUE(shown);
  input.MoveMouse(ImVec2(300.0F, 190.0F));
  EXPECT_FALSE(shown);
}

TEST(FitToWidth, CutsTheFirstLineToTheWidth) {
  UiHarness ui;
  std::string fits;
  std::string cut;
  ui.Frames(
      [&] {
        const float wide = ImGui::CalcTextSize(R"({"value":42})").x;
        fits = FitToWidth(R"({"value":42})", wide);
        cut = FitToWidth(R"({"value":42,"label":"long"})", wide);
        EXPECT_LE(ImGui::CalcTextSize(cut.c_str()).x, wide);
      },
      1);
  EXPECT_EQ(fits, R"({"value":42})");
  EXPECT_TRUE(cut.starts_with(R"({"value":)"));
  EXPECT_TRUE(cut.ends_with("…"));
}

TEST(FitToWidth, CountsALaterLineAsCutOnlyWhenItHasText) {
  UiHarness ui;
  std::vector<std::string> fitted;
  ui.Frames(
      [&] {
        const float wide = ImGui::CalcTextSize("first line").x;
        fitted = {FitToWidth("first\nsecond", wide), FitToWidth("first\r\nsecond", wide),
                  FitToWidth("first\n \n", wide)};
      },
      1);
  EXPECT_EQ(fitted, (std::vector<std::string>{"first…", "first…", "first"}));
}

}  // namespace
}  // namespace dsb::app_ui
