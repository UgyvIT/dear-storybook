#pragma once

#include <span>
#include <string_view>

#include <imgui.h>

#include "panels/cpp_highlighter.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// The colour of a highlighted token: muted theme colours only, so code reads calmly next to
/// the component under review (types in the info hue, strings in success, numbers in warning,
/// keywords brighter than names, punctuation and comments muted).
[[nodiscard]] const ImVec4& TokenColor(const Palette& palette, TokenClass kind) noexcept;

struct CodeBlockOptions {
  bool line_numbers = false;  ///< A gutter of line numbers, for code.
  /// Long lines wrap at the box instead of scrolling sideways: for a command line, which has
  /// no shape to keep. Only for text without spans.
  bool wrap = false;
  float width = 0.0F;  ///< The box's width in pixels; 0: the rest of the content region.
  float font_size = type_size::kMono;  ///< Unscaled; the Docs tab passes prose_size::kCode.
};

/// Draws `text` in monospace in a sunken box as wide as the panel (or `options.width`) and as
/// high as the text, coloured by `spans` (see HighlightCpp; empty: all of it in the primary
/// text colour). Lines wider than the box scroll sideways unless `options` wraps them, so code
/// keeps its shape.
void CodeBlock(const Tokens& tokens, const char* id, std::string_view text,
               std::span<const Token> spans, const CodeBlockOptions& options = {});

}  // namespace dsb::app_ui
