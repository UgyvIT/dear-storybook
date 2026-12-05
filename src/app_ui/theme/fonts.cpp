#include "theme/fonts.h"

#include "dsb/harness/default_fonts.h"

namespace dsb::app_ui {

Fonts LoadFonts(ImFontAtlas& atlas) {
  using harness::DefaultFont;
  if (harness::FindDefaultFont(atlas, DefaultFont::kBody) == nullptr) {
    harness::AddDefaultFonts(atlas);
  }
  return {.regular = harness::FindDefaultFont(atlas, DefaultFont::kBody),
          .semibold = harness::FindDefaultFont(atlas, DefaultFont::kStrong),
          .mono = harness::FindDefaultFont(atlas, DefaultFont::kMonospace)};
}

}  // namespace dsb::app_ui
