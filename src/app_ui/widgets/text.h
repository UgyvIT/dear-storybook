#pragma once

#include <string>
#include <string_view>

#include <imgui.h>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// The roles text plays in the chrome; each maps to one palette colour.
enum class TextTone { kPrimary, kSecondary, kMuted, kAccent, kSuccess, kWarning, kDanger };

[[nodiscard]] const ImVec4& ToneColor(const Palette& palette, TextTone tone) noexcept;

/// One line of body text.
void Text(const Tokens& tokens, std::string_view text, TextTone tone = TextTone::kPrimary);

/// Body text wrapped at the available width.
void WrappedText(const Tokens& tokens, std::string_view text, TextTone tone = TextTone::kSecondary);

/// Code, identifiers and numbers, in the monospace face.
/// `text` that acts as a link: the primary tone and an underline while hovered, `tooltip`
/// on hover. Returns whether it was clicked.
bool ClickableText(const Tokens& tokens, std::string_view text, TextTone tone,
                   std::string_view tooltip = {});

/// `text` in the monospaced face, wrapped at the window's edge: an id or a path wider than the
/// line is cut where it reaches it.
void MonoText(const Tokens& tokens, std::string_view text, TextTone tone = TextTone::kPrimary);

/// The first line of `text`, cut to fit `width` in the current font and ending in "…" when
/// anything was cut (a later line, or the end of a long one).
[[nodiscard]] std::string FitToWidth(std::string_view text, float width);

/// A section label: upper case, 12 px SemiBold, muted ("DISPLAY").
void SectionLabel(const Tokens& tokens, std::string_view text);

/// A heading of the Docs tab in SemiBold; `level` 1 to 3 (36, 28 or 24 px, prose_size). It
/// wraps at the window's edge, as a phone at twice the size is narrower than a long name.
void Heading(const Tokens& tokens, std::string_view text, int level);

}  // namespace dsb::app_ui
