#include "dsb/core/decorators.h"

namespace dsb {

Decorators MergeDecorators(const Decorators& base, const Decorators& override) {
  Decorators merged = base;
  if (!override.background.empty()) {
    merged.background = override.background;
  }
  if (override.padding) {
    merged.padding = override.padding;
  }
  if (override.container_width) {
    merged.container_width = override.container_width;
  }
  return merged;
}

}  // namespace dsb
