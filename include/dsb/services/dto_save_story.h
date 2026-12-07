#pragma once

// Requests and results of saving a story's args as a new story.

#include <cstddef>
#include <filesystem>
#include <string>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/describe/json_codec.h"

namespace dsb::services {

/// The longest story name SaveStoryParams accepts, in bytes.
inline constexpr std::size_t kMaxStoryNameBytes = 80;

/// Save the args of `story`, with `args` applied over them, as a new story `name` of the same
/// component.
struct SaveStoryParams {
  std::string story{};  ///< The story id to start from; the new story inherits from it.
  /// The new story's name: trimmed, then 1 to kMaxStoryNameBytes bytes of UTF-8 without
  /// control characters. Its id must be new to the component.
  std::string name{};
  Json args{};  ///< Partial overrides of the story's args, as for render; null keeps them.
  /// kSet when `args` are the props' own values, read-only fields included: the workbench
  /// saving what its controls hold. Args from a client stay kRefuse.
  describe::ReadOnly read_only = describe::ReadOnly::kRefuse;
  /// Append the code to the story file. The caller decides whether writing is allowed (MCP's
  /// --allow-write, the GUI on canApply); without it nothing is written.
  bool apply = false;
};

/// The code of the new story, where it goes, and whether it went there.
struct SaveStoryResult {
  std::string story_id{};  ///< The new story's id.
  std::string name{};      ///< The name as saved (trimmed).
  /// The C++ block declaring the story (see describe::BuildSavedStoryCode): LF line ends,
  /// starting with its marker line, ending with a newline.
  std::string code{};
  /// The story file: canonical when the code can be appended, otherwise as the compiler
  /// recorded it (empty when unknown).
  std::filesystem::path file{};
  bool can_apply = false;        ///< Appending to the file would be allowed and possible.
  std::string blocked_reason{};  ///< Why not, when can_apply is false.
  bool applied = false;          ///< The code was appended to the file.
};

}  // namespace dsb::services
