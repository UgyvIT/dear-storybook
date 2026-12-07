#pragma once

#include <cstddef>
#include <functional>
#include <span>
#include <string_view>
#include <vector>

#include "markdown/md_document.h"

namespace dsb::app_ui {

/// The width of `text`, a piece of `span`'s text, drawn in that span's style.
using MeasureText = std::function<float(std::string_view text, const MdSpan& span)>;

struct InlineLayoutOptions {
  float max_width = 0.0F;  ///< Lines break before they grow wider than this.
  /// Room kept before and after an inline code span, inside which its chip is drawn, so the
  /// chip never touches the neighbouring text. Not between the words of the span.
  float code_padding = 0.0F;
};

/// Whether `c` parts two words, where a line may break: a space or a tab.
[[nodiscard]] constexpr bool IsInlineSpace(char c) noexcept {
  return c == ' ' || c == '\t';
}

/// The bytes [begin, begin + length) of one span's text, placed on a line.
struct PlacedRun {
  std::size_t span = 0;  ///< Index of the span in the laid out text.
  std::size_t begin = 0;
  std::size_t length = 0;
  float x = 0.0F;  ///< Where the text starts, from the line's start (code padding excluded).
  float width = 0.0F;

  bool operator==(const PlacedRun&) const = default;
};

struct InlineLine {
  std::vector<PlacedRun> runs{};  ///< Left to right; neighbours of one span are merged.
  float width = 0.0F;             ///< To the end of the last run: spaces at the end don't count.

  bool operator==(const InlineLine&) const = default;
};

/// Breaks styled text into lines for drawing. Lines break at spaces between words, where a
/// word may run across spans ("**bold**,"); spaces at a line's start or end are dropped, and a
/// "\n" (a hard break) always starts a new line. A word wider than a whole line is broken
/// between characters. No text gives no lines.
///
/// Pure: `measure` is the only contact with fonts, so tests measure with a fake.
[[nodiscard]] std::vector<InlineLine> LayoutInline(std::span<const MdSpan> spans,
                                                   const InlineLayoutOptions& options,
                                                   const MeasureText& measure);

}  // namespace dsb::app_ui
