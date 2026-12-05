#include "ui_scale.h"

#include <algorithm>

namespace dsb::app_ui {

int LargerUiScale(int percent) noexcept {
  const auto* next = std::ranges::upper_bound(kUiScaleSteps, percent);
  return next == kUiScaleSteps.end() ? kUiScaleSteps.back() : *next;
}

int SmallerUiScale(int percent) noexcept {
  const auto* first_not_less = std::ranges::lower_bound(kUiScaleSteps, percent);
  return first_not_less == kUiScaleSteps.begin() ? kUiScaleSteps.front() : *(first_not_less - 1);
}

bool IsUiScaleStep(int percent) noexcept {
  return std::ranges::binary_search(kUiScaleSteps, percent);
}

float InterfaceScale(float content_scale, int percent) noexcept {
  return content_scale * static_cast<float>(percent) / 100.0F;
}

}  // namespace dsb::app_ui
