#include "dsb/assets/fonts.h"

#include <span>
#include <string_view>

#include "dsb_embed/InterRegular.h"
#include "dsb_embed/InterSemiBold.h"
#include "dsb_embed/JetBrainsMonoRegular.h"
#include "dsb_embed/LucideIcons.h"

namespace dsb::assets {

std::span<const unsigned char> FontBytes(Font font) noexcept {
  switch (font) {
    case Font::kInterRegular:
      return embedded::InterRegular();
    case Font::kInterSemiBold:
      return embedded::InterSemiBold();
    case Font::kJetBrainsMonoRegular:
      return embedded::JetBrainsMonoRegular();
    case Font::kLucideIcons:
      return embedded::LucideIcons();
  }
  return {};
}

std::string_view FontFileName(Font font) noexcept {
  switch (font) {
    case Font::kInterRegular:
      return "Inter-Regular.ttf";
    case Font::kInterSemiBold:
      return "Inter-SemiBold.ttf";
    case Font::kJetBrainsMonoRegular:
      return "JetBrainsMono-Regular.ttf";
    case Font::kLucideIcons:
      return "lucide.ttf";
  }
  return {};
}

}  // namespace dsb::assets
