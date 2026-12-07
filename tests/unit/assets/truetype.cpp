#include "truetype.h"

#include <memory>
#include <span>
#include <utility>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

namespace dsb::testing {

struct TrueTypeFont::State {
  stbtt_fontinfo info{};
};

std::unique_ptr<TrueTypeFont> TrueTypeFont::Open(std::span<const unsigned char> bytes) {
  auto state = std::make_unique<State>();
  if (bytes.size() < 12 || stbtt_GetFontOffsetForIndex(bytes.data(), 0) != 0
      || stbtt_InitFont(&state->info, bytes.data(), 0) == 0) {
    return nullptr;
  }
  return std::unique_ptr<TrueTypeFont>(new TrueTypeFont(std::move(state)));
}

TrueTypeFont::TrueTypeFont(std::unique_ptr<State> state) : state_(std::move(state)) {}

TrueTypeFont::~TrueTypeFont() = default;

bool TrueTypeFont::HasGlyph(char32_t code_point) const {
  return stbtt_FindGlyphIndex(&state_->info, static_cast<int>(code_point)) != 0;
}

int TrueTypeFont::AdvanceWidth(char32_t code_point) const {
  int advance = 0;
  int left_bearing = 0;
  stbtt_GetCodepointHMetrics(&state_->info, static_cast<int>(code_point), &advance, &left_bearing);
  return advance;
}

}  // namespace dsb::testing
