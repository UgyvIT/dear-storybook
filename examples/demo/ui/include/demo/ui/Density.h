#pragma once

namespace demo::ui {

/// How much room components take. Compact suits data-heavy tools, Spacious touch screens.
enum class Density {
  Compact,   ///< Controls one grid step lower, paddings at 75 %.
  Normal,    ///< The design sizes.
  Spacious,  ///< Controls one grid step higher, paddings at 125 %.
};

}  // namespace demo::ui
