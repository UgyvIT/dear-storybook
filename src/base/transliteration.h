#pragma once

#include <string_view>

namespace dsb::detail {

/// Lower-case ASCII spelling of a non-ASCII letter ("Ő" -> "o", "ß" -> "ss", "Ж" -> "zh").
/// Covers Latin-1 Supplement, Latin Extended-A, common Latin Extended-B letters and the
/// Russian and Ukrainian Cyrillic alphabets. Returns an empty view for anything else.
[[nodiscard]] std::string_view TransliterateLower(char32_t code_point) noexcept;

}  // namespace dsb::detail
