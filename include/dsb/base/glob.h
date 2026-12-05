#pragma once

#include <string_view>

namespace dsb {

/// Shell-style wildcard matching on whole strings, used by every `--filter` and MCP `filter`.
///
/// `*` matches any run of characters (including `/` and the empty run), `?` matches exactly one
/// code point, and every other character matches itself. ASCII letters compare
/// case-insensitively, so "display/*" matches "Display/Status badge".
[[nodiscard]] bool GlobMatch(std::string_view pattern, std::string_view text);

/// True if `text` matches any of the comma-separated patterns in `patterns` ("A/*,B/*").
/// An empty `patterns` string matches everything.
[[nodiscard]] bool GlobMatchAny(std::string_view patterns, std::string_view text);

}  // namespace dsb
