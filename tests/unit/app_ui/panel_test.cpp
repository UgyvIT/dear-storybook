#include "panel.h"

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

namespace dsb::app_ui {
namespace {

class FakePanel final : public Panel {
 public:
  [[nodiscard]] std::string_view Id() const override { return "canvas"; }
  [[nodiscard]] std::string_view Title() const override { return "Canvas"; }
  [[nodiscard]] char32_t Icon() const override { return icons::kFrame; }
  void Draw(AppContext& /*app*/) override {}
};

TEST(Panel, NamesItsWindowByIdWithTheIconAndTitleShown) {
  const FakePanel panel;
  EXPECT_EQ(WindowName(panel), assets::IconUtf8(icons::kFrame) + "  Canvas###canvas");
}

}  // namespace
}  // namespace dsb::app_ui
