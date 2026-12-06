#include "background.h"

#include <cstdint>
#include <optional>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/image_matchers.h"

namespace dsb::harness {
namespace {

// Paints the zone "brand" a colour of its own and leaves every other zone to the defaults.
class BrandAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {}
  void LoadFonts(float /*scale*/) override {}
  [[nodiscard]] std::optional<std::uint32_t> BackgroundColor(std::string_view zone) const override {
    if (zone == "brand" || zone == "transparent") {
      return IM_COL32(0x12, 0x34, 0x56, 0x78);
    }
    return std::nullopt;
  }
};

// A style whose three background colours tell apart which one a zone took.
ImGuiStyle ZoneStyle() {
  ImGuiStyle style;
  style.Colors[ImGuiCol_WindowBg] = ImVec4(1.0F, 0.0F, 0.0F, 0.5F);
  style.Colors[ImGuiCol_FrameBg] = ImVec4(0.0F, 1.0F, 0.0F, 0.5F);
  style.Colors[ImGuiCol_PopupBg] = ImVec4(0.0F, 0.0F, 1.0F, 0.5F);
  return style;
}

TEST(BackgroundColour, TakesTheAdaptersColourOpaque) {
  EXPECT_EQ(BackgroundColour("brand", BrandAdapter{}, ZoneStyle()),
            (Rgba8{.r = 0x12, .g = 0x34, .b = 0x56, .a = 255}));
}

TEST(BackgroundColour, TakesTheStylesColourForAZoneTheAdapterLeavesOpaque) {
  const BrandAdapter adapter;
  const ImGuiStyle style = ZoneStyle();
  EXPECT_EQ(BackgroundColour("sunken", adapter, style),
            (Rgba8{.r = 0, .g = 255, .b = 0, .a = 255}));
  EXPECT_EQ(BackgroundColour("frame", adapter, style), (Rgba8{.r = 0, .g = 0, .b = 255, .a = 255}));
  EXPECT_EQ(BackgroundColour("window", adapter, style),
            (Rgba8{.r = 255, .g = 0, .b = 0, .a = 255}));
  EXPECT_EQ(BackgroundColour("anything", adapter, style),
            (Rgba8{.r = 255, .g = 0, .b = 0, .a = 255}));
}

TEST(BackgroundColour, LeavesTransparentTransparentWhateverTheAdapterSays) {
  EXPECT_EQ(BackgroundColour("transparent", BrandAdapter{}, ZoneStyle()), Rgba8{});
}

TEST(BackgroundColour, HoldsAStyleColourOutsideZeroToOneToTheBytesRange) {
  ImGuiStyle style;
  style.Colors[ImGuiCol_WindowBg] = ImVec4(1.5F, -0.25F, 0.5F, 1.0F);
  EXPECT_EQ(BackgroundColour("window", BrandAdapter{}, style),
            (Rgba8{.r = 255, .g = 0, .b = 128, .a = 255}));
}

}  // namespace
}  // namespace dsb::harness
