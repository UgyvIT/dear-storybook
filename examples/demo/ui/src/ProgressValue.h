#pragma once

// The value of demo::ui::ProgressBar as the line above its track shows it.

#include <string>

namespace demo::ui::detail {

/// `value`, from 0 to 1, as a whole percentage, "37 %". Rounded down, so that "100 %" means the
/// work is done.
[[nodiscard]] std::string ProgressPercentText(float value);

}  // namespace demo::ui::detail
