// RenderWithin (ADR 0005): inside the limit the pixels are a full Render's, outside it the
// target keeps its own, for rectangles, antialiased triangles and text, at density 1 and 2.

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/render/software_renderer.h"

#include "support/imgui_fixture.h"

namespace dsb::render {
namespace {

using testing::ImGuiFixture;

constexpr Rgba8 kBackground{16, 16, 16, 255};
constexpr Rgba8 kMarker{1, 2, 3, 4};

// Rectangles on the fast path, an antialiased circle and outline, and text: every kind of
// primitive the renderer draws, crossing any limit the tests pick.
void DrawScene() {
  ImDrawList* draw = ImGui::GetBackgroundDrawList();
  draw->AddRectFilled({4, 4}, {60, 20}, IM_COL32(200, 100, 50, 255));
  draw->AddCircleFilled({40, 30}, 14.0F, IM_COL32(40, 160, 220, 200));
  draw->AddRect({10, 18}, {70, 44}, IM_COL32_WHITE, 4.0F, 1.5F, 0);
  draw->AddText({12, 24}, IM_COL32(230, 230, 230, 255), "Within 42");
}

// `full` is the reference; `limited` starts as `marker` everywhere, with the limit reset to the
// background, as a session resets its damage before drawing it.
Image RenderLimited(ImGuiFixture& imgui, const Image& full, const Rect& limit) {
  Image limited(full.Width(), full.Height(), kMarker);
  const Rect inside = Intersect(limit, limited.Bounds());
  for (int y = inside.y; y < inside.Bottom(); ++y) {
    for (int x = inside.x; x < inside.Right(); ++x) {
      limited.At(x, y) = kBackground;
    }
  }
  imgui.Renderer().RenderWithin(imgui.DrawData(), limited, limit);
  return limited;
}

void ExpectSplit(const Image& full, const Image& limited, const Rect& limit) {
  int differing = 0;
  for (int y = 0; y < full.Height(); ++y) {
    for (int x = 0; x < full.Width(); ++x) {
      const Rgba8 expected = limit.Contains(x, y) ? full.At(x, y) : kMarker;
      differing += limited.At(x, y) == expected ? 0 : 1;
    }
  }
  EXPECT_EQ(differing, 0) << "limit " << limit.x << "," << limit.y << " " << limit.width << "x"
                          << limit.height;
}

class RenderWithin : public ::testing::TestWithParam<float> {};

TEST_P(RenderWithin, MatchesAFullRenderInsideAndKeepsTheTargetOutside) {
  ImGuiFixture imgui(80, 50);
  imgui.Frames(DrawScene);
  imgui.DrawData().FramebufferScale = {GetParam(), GetParam()};
  const Image full = imgui.Render(kBackground);
  for (const Rect limit : {Rect{0, 0, full.Width(), full.Height()}, Rect{7, 9, 23, 17},
                           Rect{full.Width() / 2, 0, 5, full.Height()}, Rect{3, 30, 61, 1}}) {
    ExpectSplit(full, RenderLimited(imgui, full, limit), limit);
  }
}

INSTANTIATE_TEST_SUITE_P(Densities, RenderWithin, ::testing::Values(1.0F, 2.0F));

TEST(RenderWithinLimits, ALimitOutsideTheTargetDrawsNothing) {
  ImGuiFixture imgui(80, 50);
  imgui.Frames(DrawScene);
  Image target(80, 50, kMarker);
  RenderStats stats;
  imgui.Renderer().RenderWithin(imgui.DrawData(), target, Rect{100, 100, 10, 10}, &stats);
  EXPECT_EQ(target, Image(80, 50, kMarker));
  EXPECT_EQ(stats.pixels_shaded, 0);
}

TEST(RenderWithinLimits, ALimitChangesWhatIsDrawnNotWhatIsCounted) {
  ImGuiFixture imgui(80, 50);
  imgui.Frames([] {
    DrawScene();
    ImGui::GetBackgroundDrawList()->AddCallback([](const ImDrawList*, const ImDrawCmd*) {},
                                                nullptr);
  });
  RenderStats full;
  (void)imgui.Render(kBackground, &full);
  Image target(80, 50, kBackground);
  RenderStats limited;
  imgui.Renderer().RenderWithin(imgui.DrawData(), target, Rect{0, 0, 1, 1}, &limited);
  EXPECT_EQ(limited.skipped_callbacks, full.skipped_callbacks);
  EXPECT_EQ(limited.unknown_textures, full.unknown_textures);
  EXPECT_EQ(limited.malformed_commands, full.malformed_commands);
  EXPECT_LT(limited.pixels_shaded, full.pixels_shaded);
}

}  // namespace
}  // namespace dsb::render
