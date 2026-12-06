#pragma once

#include <string>
#include <string_view>

namespace dsb::services {

/// Whether `content`, a story file, already has the marker line of `story_id` (see
/// describe::SavedStoryMarker): a line that is the marker apart from surrounding whitespace,
/// so the marker of "badge--waiting-2" does not count for "badge--waiting".
[[nodiscard]] bool HasSavedStory(std::string_view content, std::string_view story_id);

/// Whether `content` has `identifier` as a whole C++ identifier, not as part of a longer one.
[[nodiscard]] bool HasIdentifier(std::string_view content, std::string_view identifier);

/// `content` with `block` (LF line ends, ending with a newline) appended: a missing final
/// newline is added first, then a blank line separates the block from what precedes it.
/// Content that uses CRLF line ends, judged by its first line end, gets the block in CRLF
/// too. Nothing that is already there changes.
[[nodiscard]] std::string AppendBlock(std::string_view content, std::string_view block);

}  // namespace dsb::services
