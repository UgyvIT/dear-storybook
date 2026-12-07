#include "control_row.h"

#include <limits>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/describe/reflector.h"

#include "controls_harness.h"
#include "support/field_at.h"
#include "support/sample_components.h"

namespace dsb::controls {
namespace {

using dsb::testing::FieldAt;
using testing::ControlsHarness;

class IsModifiedTest : public ::testing::Test {
 protected:
  sample::TableProps props_;
  sample::TableProps defaults_;
  describe::ArgBuffers buffers_;
  describe::FieldTree tree_ = describe::Reflect(props_, buffers_);
  describe::FieldTree default_tree_ = describe::Reflect(defaults_);

  [[nodiscard]] bool Modified(const char* path) {
    return IsModified(FieldAt(tree_, path), default_tree_.Find(path));
  }
};

TEST_F(IsModifiedTest, ComparesScalarsByValue) {
  EXPECT_FALSE(Modified("/weights/0"));
  ASSERT_TRUE(ApplyValue(FieldAt(tree_, "/weights/0"), describe::FieldValue(0.5), buffers_));
  EXPECT_TRUE(Modified("/weights/0"));
}

TEST_F(IsModifiedTest, ComparesContainersByContent) {
  EXPECT_FALSE(Modified("/weights"));
  ASSERT_TRUE(ApplyValue(FieldAt(tree_, "/weights/1"), describe::FieldValue(0.5), buffers_));
  EXPECT_TRUE(Modified("/weights"));
}

TEST_F(IsModifiedTest, IsFalseWithoutADefault) {
  EXPECT_FALSE(IsModified(FieldAt(tree_, "/rows/0"), nullptr));
}

TEST_F(IsModifiedTest, RefusesValuesOfTheWrongType) {
  EXPECT_FALSE(ApplyValue(FieldAt(tree_, "/weights/0"), describe::FieldValue(true), buffers_));
  EXPECT_FLOAT_EQ(props_.weights[0], 0.25F);
}

// Whatever the control, NaN and infinities stay out of the args: JSON holds neither. A colour's
// picker takes typed floats too, once its options ask for them.
TEST(ApplyValue, RefusesNumbersJsonCannotHold) {
  sample::CardProps props;
  describe::ArgBuffers buffers;
  const describe::FieldTree tree = describe::Reflect(props, buffers);
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float inf = std::numeric_limits<float>::infinity();
  const describe::Field& accent = FieldAt(tree, "/accent");
  EXPECT_FALSE(ApplyValue(accent, describe::FieldValue(describe::Color4{.r = nan}), buffers));
  EXPECT_FALSE(ApplyValue(accent, describe::FieldValue(describe::Color4{.a = inf}), buffers));
  EXPECT_FALSE(ApplyValue(FieldAt(tree, "/padding"),
                          describe::FieldValue(describe::Vec2{.y = -inf}), buffers));
  EXPECT_FLOAT_EQ(props.accent.x, 0.42F);
  EXPECT_FLOAT_EQ(props.accent.w, 1.0F);
  EXPECT_FLOAT_EQ(props.padding.y, 8.0F);
  EXPECT_TRUE(ApplyValue(accent, describe::FieldValue(describe::Color4{.r = 1.0F}), buffers));
}

struct DocumentedProps {
  int count = 3;
};

template <class V>
void Describe(DocumentedProps& p, V& v) {
  v.field("count", p.count).doc("How many orders wait.");
}

// Whether a tooltip shows after the mouse rested on the label of the first row.
bool TooltipOverTheLabel(const ControlsOptions& options) {
  ControlsHarness<DocumentedProps> panel(options);
  panel.Input().Frames(2);
  // The first row's label: past the panel's padding and the modified dot, one frame high.
  panel.Input().MoveMouse(ImVec2(40.0F, 8.0F + (ImGui::GetFrameHeight() * 0.5F)));
  panel.Input().Frames(60);  // past the tooltip delay
  const ImGuiWindow* tooltip = ImGui::FindWindowByName("##Tooltip_00");
  return tooltip != nullptr && tooltip->Active;
}

TEST(ControlRow, ShowsAFieldsDocWhenItsLabelIsHovered) {
  EXPECT_TRUE(TooltipOverTheLabel({}));
  EXPECT_FALSE(TooltipOverTheLabel({.show_docs_tooltips = false}));
}

}  // namespace
}  // namespace dsb::controls
