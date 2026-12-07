#include "control_row.h"

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/describe/reflector.h"

#include "controls_harness.h"
#include "support/sample_components.h"

namespace dsb::controls {
namespace {

using testing::ControlsHarness;

class IsModifiedTest : public ::testing::Test {
 protected:
  sample::TableProps props_;
  sample::TableProps defaults_;
  describe::ArgBuffers buffers_;
  describe::FieldTree tree_ = describe::Reflect(props_, buffers_);
  describe::FieldTree default_tree_ = describe::Reflect(defaults_);

  [[nodiscard]] bool Modified(const char* path) {
    return IsModified(*tree_.Find(path), default_tree_.Find(path));
  }
};

TEST_F(IsModifiedTest, ComparesScalarsByValue) {
  EXPECT_FALSE(Modified("/weights/0"));
  ASSERT_TRUE(ApplyValue(*tree_.Find("/weights/0"), describe::FieldValue(0.5), buffers_));
  EXPECT_TRUE(Modified("/weights/0"));
}

TEST_F(IsModifiedTest, ComparesContainersByContent) {
  EXPECT_FALSE(Modified("/weights"));
  ASSERT_TRUE(ApplyValue(*tree_.Find("/weights/1"), describe::FieldValue(0.5), buffers_));
  EXPECT_TRUE(Modified("/weights"));
}

TEST_F(IsModifiedTest, IsFalseWithoutADefault) {
  EXPECT_FALSE(IsModified(*tree_.Find("/rows/0"), nullptr));
}

TEST_F(IsModifiedTest, RefusesValuesOfTheWrongType) {
  EXPECT_FALSE(ApplyValue(*tree_.Find("/weights/0"), describe::FieldValue(true), buffers_));
  EXPECT_FLOAT_EQ(props_.weights[0], 0.25F);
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
