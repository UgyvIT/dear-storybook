#pragma once

// The value of demo::ui::Slider as the line above its track shows it.

#include <string>

#include "demo/ui/Slider.h"

namespace demo::ui::detail {

/// `value` with as many decimals as the step has (at most six), so stepped values print exactly;
/// continuous values with none over wide ranges and two over narrow ones. The unit follows after
/// a space.
[[nodiscard]] std::string SliderValueText(float value, const SliderProps& props);

}  // namespace demo::ui::detail
