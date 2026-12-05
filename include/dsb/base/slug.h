#pragma once

#include <string>
#include <string_view>

namespace dsb {

/// Turns a human title into a stable ASCII identifier: "Kijelzők/Állapotcímke" ->
/// "kijelzok-allapotcimke".
///
/// Letters are transliterated to ASCII and lower-cased, digits are kept, apostrophes vanish
/// ("Don't" -> "dont"), and every other run of characters (spaces, slashes, punctuation,
/// unmappable scripts) becomes a single '-'. Leading and trailing dashes are trimmed, so the
/// result never contains "--". An input without any usable character yields "x".
[[nodiscard]] std::string Slugify(std::string_view utf8_text);

/// The identifier of a component: the slug of its title ("Display/Status badge" ->
/// "display-status-badge").
[[nodiscard]] std::string MakeComponentId(std::string_view component_title);

/// The identifier of a story: "<component id>--<story slug>". Because slugs never contain "--",
/// the separator is unambiguous. It names deep links, snapshot directories and MCP arguments.
[[nodiscard]] std::string MakeStoryId(std::string_view component_title,
                                      std::string_view story_name);

}  // namespace dsb
