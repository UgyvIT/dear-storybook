#pragma once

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

void MonoText(const Tokens& tokens, std::string_view text, TextTone tone = TextTone::kPrimary);

/// A section label: upper case, 12 px SemiBold, muted ("DISPLAY").
void SectionLabel(const Tokens& tokens, std::string_view text);

/// A heading of the Docs tab in SemiBold; `level` 1 to 3 (28, 22 or 18 px, prose_size).
void Heading(const Tokens& tokens, std::string_view text, int level);

}  // namespace dsb::app_ui
