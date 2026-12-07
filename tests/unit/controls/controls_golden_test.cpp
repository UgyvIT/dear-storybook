#include <cmath>
#include <cstdint>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/harness/default_host_adapter.h"

#include "controls_harness.h"
#include "support/field_at.h"
#include "support/golden_image.h"
#include "support/sample_components.h"

namespace dsb::controls {
namespace {

using dsb::testing::FieldAt;
using testing::ControlsHarness;
using testing::PanelSize;

// Draws the panel in the workbench's theme and fonts and returns it after it settled.
template <class Props>
Image Settled(ControlsHarness<Props>& panel, const char* theme) {
  (void)panel.Fixture().Context();
  harness::DefaultHostAdapter adapter;
  adapter.LoadFonts(1.0F);
  adapter.ApplyMode(Mode{.theme = theme});
  panel.Input().Frames(3);
  const ImVec4 surface = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
  const auto byte = [](float channel) {
    return static_cast<std::uint8_t>(std::lround(channel * 255.0F));
  };
  return panel.Fixture().Render({byte(surface.x), byte(surface.y), byte(surface.z), 255});
}

// Colours, a 2D vector and a group, with the title modified (dot and reset button).
TEST(ControlsGolden, DrawsValuesAndAGroup) {
  ControlsHarness<sample::CardProps> panel({}, PanelSize{.width = 360, .height = 250});
  ASSERT_TRUE(FieldAt(panel.Tree(), "/title").Set(std::string("Order 2048"), panel.Buffers()));
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("controls/card_dark.png", Settled(panel, "dark")));
}

// Lists of groups and of values, an empty optional and an engaged one, in the light theme.
TEST(ControlsGolden, DrawsListsAndOptionals) {
  ControlsHarness<sample::TableProps> panel({}, PanelSize{.width = 360, .height = 780});
  EXPECT_TRUE(
      dsb::testing::MatchesGoldenImage("controls/table_light.png", Settled(panel, "light")));
}

}  // namespace
}  // namespace dsb::controls
