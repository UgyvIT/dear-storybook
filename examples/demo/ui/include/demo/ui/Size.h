#pragma once

#include <cstddef>

namespace demo::ui {

/// The size of a control. Medium suits most layouts; Small fits toolbars and table rows, Large
/// the main call to action of a page.
enum class Size {
  Small,
  Medium,
  Large,
};

/// The number of sizes, for tables indexed by Size.
inline constexpr std::size_t kSizeCount = 3;

}  // namespace demo::ui
