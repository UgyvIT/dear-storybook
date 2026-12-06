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
  EXPECT_EQ(ClassifyLayout(ImVec2(719.0F, 800.0F), false), LayoutClass::kCompact);
  EXPECT_EQ(ClassifyLayout(ImVec2(720.0F, 800.0F), false), LayoutClass::kDesktop);
}

TEST(LayoutClassTest, TouchNeedsMoreRoom) {
  EXPECT_EQ(ClassifyLayout(ImVec2(800.0F, 1000.0F), false), LayoutClass::kDesktop);
  EXPECT_EQ(ClassifyLayout(ImVec2(800.0F, 1000.0F), true), LayoutClass::kCompact);
  // A phone held sideways is wide but short.
  EXPECT_EQ(ClassifyLayout(ImVec2(915.0F, 412.0F), false), LayoutClass::kDesktop);
  EXPECT_EQ(ClassifyLayout(ImVec2(915.0F, 412.0F), true), LayoutClass::kCompact);
}

TEST(LayoutClassTest, HasNamesForThePage) {
  EXPECT_EQ(LayoutClassName(LayoutClass::kDesktop), "desktop");
  EXPECT_EQ(LayoutClassName(LayoutClass::kCompact), "compact");
}

}  // namespace
}  // namespace dsb::app_ui
