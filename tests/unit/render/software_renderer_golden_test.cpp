// Whole ImGui frames drawn by the software renderer, compared pixel for pixel with reviewed
// PNGs in tests/golden/render/. Run with DSB_UPDATE_GOLDEN=1 after an intended change and look
// at every image before committing it.

#include <array>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/golden_image.h"
#include "support/imgui_fixture.h"

namespace dsb::render {
namespace {

using testing::ImGuiFixture;
using testing::MatchesGoldenImage;

constexpr Rgba8 kBackdrop{24, 26, 32, 255};

// What the widgets edit; owned by the test so that frames are independent of other tests.
struct WidgetState {
  bool checked = true;
  float value = 0.4F;
  std::array<char, 32> text{"Editable"};
  int choice = 1;
};

void DrawWidgets(WidgetState& state) {
  ImGui::SetNextWindowPos({10, 10});
  ImGui::SetNextWindowSize({300, 220});
  ImGui::Begin("Widgets", nullptr, ImGuiWindowFlags_NoCollapse);
  ImGui::Text("Software rendered");
  ImGui::Button("Button");
  ImGui::SameLine();
  ImGui::Checkbox("Checkbox", &state.checked);
  ImGui::SliderFloat("Slider", &state.value, 0.0F, 1.0F);
  ImGui::InputText("Input", state.text.data(), state.text.size());
  ImGui::ProgressBar(0.65F, {-1, 0});
  ImGui::Separator();
  ImGui::RadioButton("One", &state.choice, 0);
  ImGui::SameLine();
  ImGui::RadioButton("Two", &state.choice, 1);
  ImGui::ColorButton("Swatch", {0.9F, 0.5F, 0.2F, 1.0F});
  ImGui::SameLine();
  ImGui::ColorButton("Translucent", {0.2F, 0.6F, 0.9F, 0.5F});  // over a checkerboard
  ImGui::End();
}

void DrawPrimitives() {
  ImDrawList& draw = *ImGui::GetBackgroundDrawList();
  draw.AddRectFilled({10, 10}, {70, 50}, IM_COL32(230, 90, 60, 255), 8.0F);
  draw.AddRect({80, 10}, {140, 50}, IM_COL32(240, 240, 240, 255), 0.0F, 3.0F);
  draw.AddCircleFilled({170, 30}, 20.0F, IM_COL32(80, 180, 120, 255));
  draw.AddCircle({30, 85}, 22.0F, IM_COL32(250, 210, 80, 255), 0, 2.0F);
  draw.AddLine({60, 65}, {120, 110}, IM_COL32(120, 160, 250, 255), 4.0F);
  draw.AddTriangleFilled({130, 110}, {160, 65}, {190, 110}, IM_COL32(200, 120, 230, 200));
  draw.AddBezierCubic({10, 115}, {60, 60}, {120, 170}, {190, 115}, IM_COL32(255, 255, 255, 160),
                      1.5F);
  draw.AddRectFilledMultiColor({80, 60}, {120, 80}, IM_COL32(255, 0, 0, 255),
                               IM_COL32(0, 255, 0, 255), IM_COL32(0, 0, 255, 255),
                               IM_COL32(255, 255, 255, 0));
  draw.AddText({12, 52}, IM_COL32(255, 255, 255, 255), "Text 123");
}

void DrawClipped() {
  ImDrawList& draw = *ImGui::GetBackgroundDrawList();
  draw.AddRect({19, 19}, {101, 61}, IM_COL32(255, 255, 255, 80));
  draw.PushClipRect({20, 20}, {100, 60});
  draw.AddCircleFilled({20, 20}, 30.0F, IM_COL32(230, 90, 60, 255));
  draw.AddRectFilled({70, 40}, {140, 90}, IM_COL32(80, 180, 120, 255), 6.0F);
  draw.AddText({30, 52}, IM_COL32(255, 255, 255, 255), "Clipped text runs past the edge");
  draw.PopClipRect();
}

TEST(SoftwareRendererGolden, DrawsTheStandardWidgets) {
  ImGuiFixture imgui(320, 240);
  WidgetState state;
  imgui.Frames([&] { DrawWidgets(state); }, 2);  // the first frame lays out, the second is stable
  EXPECT_TRUE(MatchesGoldenImage("render/widgets.png", imgui.Render(kBackdrop)));
}

TEST(SoftwareRendererGolden, DrawsAntialiasedPrimitives) {
  ImGuiFixture imgui(200, 120);
  imgui.Frames(DrawPrimitives);
  EXPECT_TRUE(MatchesGoldenImage("render/primitives.png", imgui.Render(kBackdrop)));
}

TEST(SoftwareRendererGolden, ClipsToTheClipRectangle) {
  ImGuiFixture imgui(160, 100);
  imgui.Frames(DrawClipped);
  EXPECT_TRUE(MatchesGoldenImage("render/clipping.png", imgui.Render(kBackdrop)));
}

TEST(SoftwareRendererGolden, LeavesUntouchedPixelsTransparent) {
  // Rendering over transparent black yields premultiplied colour with real alpha, which the
  // snapshot pipeline unpremultiplies into a PNG with a transparent background.
  ImGuiFixture imgui(200, 120);
  imgui.Frames(DrawPrimitives);
  const Image image = imgui.Render({0, 0, 0, 0});
  EXPECT_EQ(image.At(199, 0), (Rgba8{0, 0, 0, 0}));
  EXPECT_EQ(image.At(40, 30).a, 255);  // inside the opaque rounded rectangle
}

}  // namespace
}  // namespace dsb::render
