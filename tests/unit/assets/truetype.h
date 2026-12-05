#pragma once

// A minimal TrueType reader for the font tests, backed by stb_truetype.

#include <memory>
#include <span>

namespace dsb::testing {

class TrueTypeFont {
 public:
  /// Parses `bytes`, which must outlive the object; returns null for data that is not a font.
  [[nodiscard]] static std::unique_ptr<TrueTypeFont> Open(std::span<const unsigned char> bytes);

  TrueTypeFont(const TrueTypeFont&) = delete;
  TrueTypeFont& operator=(const TrueTypeFont&) = delete;
  TrueTypeFont(TrueTypeFont&&) = delete;
  TrueTypeFont& operator=(TrueTypeFont&&) = delete;
  ~TrueTypeFont();

  /// Whether the font maps `code_point` to a glyph.
  [[nodiscard]] bool HasGlyph(char32_t code_point) const;

  /// The width of `code_point`'s glyph in font units.
  [[nodiscard]] int AdvanceWidth(char32_t code_point) const;

 private:
  struct State;
  explicit TrueTypeFont(std::unique_ptr<State> state);
  std::unique_ptr<State> state_;
};

}  // namespace dsb::testing
