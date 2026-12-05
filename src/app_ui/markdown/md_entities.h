#pragma once

#include <string>
#include <string_view>

namespace dsb::app_ui {

/// The text a character reference stands for: numeric ones ("&#169;", "&#xA9;") and the named
/// ones that turn up in docs ("&amp;", "&lt;", "&nbsp;", "&mdash;", "&rarr;", ...), as UTF-8.
/// Any other reference is returned as written, which reads better than a guess. A numeric
/// reference to no character (zero, a surrogate, beyond U+10FFFF) gives U+FFFD, as CommonMark
/// says.
[[nodiscard]] std::string DecodeEntity(std::string_view entity);

}  // namespace dsb::app_ui
