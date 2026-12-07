#pragma once

#include <span>

#include "markdown/md_document.h"
#include "panels/cpp_highlighter.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// The space above and below a block, in unscaled pixels. Between two blocks the larger of the
/// two applies, as margins collapse on the web, so a heading after a paragraph gets the
/// heading's room and not the sum.
struct BlockMargins {
  float top = 0.0F;
  float bottom = 0.0F;
};

[[nodiscard]] BlockMargins MarginsOf(const MdBlock& block) noexcept;

/// How far a block is indented for its lists and quotes, in unscaled pixels.
[[nodiscard]] float IndentOf(const MdBlock& block) noexcept;

/// Draws `block` from the cursor, `width` pixels wide, ending with an item that covers it, so
/// ImGui::GetItemRectMax() is its bottom. A list item draws its marker in the indent left of
/// the cursor; `highlight` colours a code block (empty: plain).
void DrawBlock(const Tokens& tokens, const MdBlock& block, std::span<const Token> highlight,
               float width);

/// Draws the bars of `block`'s quotes beside it, `left` being the document's left edge. Each
/// bar runs from `top` to `bottom`, or from `joined_top` (the previous block's bottom) for the
/// quotes the previous block shares, so a quote of several blocks has one unbroken bar.
void DrawQuoteBars(const Tokens& tokens, const MdBlock& block, float left, float joined_top,
                   float top, float bottom);

}  // namespace dsb::app_ui
