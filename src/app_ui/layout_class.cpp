#include "layout_class.h"

#include <string_view>

namespace dsb::app_ui {

LayoutClass ClassifyLayout(ImVec2 size, bool touch) noexcept {
  const bool narrow = size.x < kCompactWidth || (touch && size.y < kCompactTouchHeight);
  return narrow ? LayoutClass::kCompact : LayoutClass::kDesktop;
}

std::string_view LayoutClassName(LayoutClass layout) noexcept {
  return layout == LayoutClass::kCompact ? "compact" : "desktop";
}

}  // namespace dsb::app_ui
