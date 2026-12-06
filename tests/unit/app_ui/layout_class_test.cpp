#include "layout_class.h"

#include <gtest/gtest.h>

namespace dsb::app_ui {
namespace {

TEST(LayoutClassTest, AWideWindowDocksThePanels) {
  EXPECT_EQ(ClassifyLayout(ImVec2(1280.0F, 800.0F), false), LayoutClass::kDesktop);
  EXPECT_EQ(ClassifyLayout(ImVec2(1280.0F, 800.0F), true), LayoutClass::kDesktop);
}

TEST(LayoutClassTest, ANarrowWindowShowsOneViewAtATime) {
  EXPECT_EQ(ClassifyLayout(ImVec2(390.0F, 844.0F), false), LayoutClass::kCompact);
  // A tablet held upright, or a window a third of a laptop's screen wide: docked, the canvas
  // would keep only a strip between the side panels.
  EXPECT_EQ(ClassifyLayout(ImVec2(800.0F, 1000.0F), false), LayoutClass::kCompact);
  EXPECT_EQ(ClassifyLayout(ImVec2(959.0F, 800.0F), false), LayoutClass::kCompact);
  EXPECT_EQ(ClassifyLayout(ImVec2(960.0F, 800.0F), false), LayoutClass::kDesktop);
}

TEST(LayoutClassTest, TouchNeedsMoreHeight) {
  EXPECT_EQ(ClassifyLayout(ImVec2(1000.0F, 500.0F), false), LayoutClass::kDesktop);
  EXPECT_EQ(ClassifyLayout(ImVec2(1000.0F, 500.0F), true), LayoutClass::kCompact);
  // A phone held sideways is short, and narrower than the docked panels need anyway.
  EXPECT_EQ(ClassifyLayout(ImVec2(915.0F, 412.0F), false), LayoutClass::kCompact);
  EXPECT_EQ(ClassifyLayout(ImVec2(915.0F, 412.0F), true), LayoutClass::kCompact);
}

TEST(LayoutClassTest, HasNamesForThePage) {
  EXPECT_EQ(LayoutClassName(LayoutClass::kDesktop), "desktop");
  EXPECT_EQ(LayoutClassName(LayoutClass::kCompact), "compact");
}

}  // namespace
}  // namespace dsb::app_ui
